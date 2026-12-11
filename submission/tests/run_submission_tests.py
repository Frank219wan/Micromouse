"""End-to-end tests for submission/Main.c with the ORIGINAL mms-c API.

For every case the PACKAGES[] line of Main.c is replaced (exactly what the
lecturer does), the file is compiled together with the original mms-c API.c
(void turnLeft/turnRight/setColor...), and the binary is driven through the
real text protocol by mms_protocol_sim.py.

Suites
  edge        hand-built mazes: package at start, duplicates, out-of-order,
              unreachable package / drop-off, 10 packages, Condition A stop.
  reference   mazes and package lists from the repository's virtual-MMS
              driver (tests/dfs_experiment_driver.c, strict build without
              MISSION_DYNAMIC). Total moves, turns and completion must match
              the existing strict implementation exactly.

Usage:
  python3 run_submission_tests.py --api DIR [--reference EXPERIMENT_ORIGINAL]
                                  [--mazes tests/mazes] [--seeds N] [--cc gcc]
"""
import argparse
import csv
import io
import os
import re
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mms_protocol_sim as sim  # noqa: E402

HERE = os.path.dirname(os.path.abspath(__file__))
MAIN_C = os.path.join(HERE, "..", "Main.c")
PACKAGE_LINE = re.compile(r"^static const Point PACKAGES\[\] = \{.*\};$", re.M)


class Builder:
    def __init__(self, cc, api_dir, workdir, guided, main_c=MAIN_C, settings=()):
        self.cc, self.api_dir, self.workdir = cc, api_dir, workdir
        self.guided = guided
        with open(main_c) as handle:
            self.source = handle.read()
        for setting in settings:
            name, value = setting.split("=", 1)
            pattern = re.compile(rf"^#define {re.escape(name)} \S+$", re.M)
            assert len(pattern.findall(self.source)) == 1, f"no single #define {name}"
            self.source = pattern.sub(f"#define {name} {value}", self.source)
        assert len(PACKAGE_LINE.findall(self.source)) == 1
        self.cache = {}

    def build(self, packages):
        key = tuple(packages)
        if key in self.cache:
            return self.cache[key]
        body = ", ".join(f"{{{x}, {y}}}" for x, y in packages)
        text = PACKAGE_LINE.sub(
            f"static const Point PACKAGES[] = {{{body}}};", self.source)
        if self.guided:
            text = text.replace("#define DFS_TARGET_GUIDED 0", "#define DFS_TARGET_GUIDED 1")
        name = f"m{len(self.cache)}"
        src = os.path.join(self.workdir, name + ".c")
        exe = os.path.join(self.workdir, name)
        with open(src, "w") as handle:
            handle.write(text)
        # Main.c must be warning-free; the lecturer's API.c is compiled as is.
        subprocess.run(
            [self.cc, "-std=c11", "-O2", "-Wall", "-Wextra", "-pedantic", "-Werror",
             "-isystem", self.api_dir, "-c", src, "-o", exe + ".o"], check=True)
        api_obj = os.path.join(self.workdir, "API.o")
        if not os.path.exists(api_obj):
            subprocess.run([self.cc, "-O2", "-w", "-c",
                            os.path.join(self.api_dir, "API.c"), "-o", api_obj],
                           check=True)
        subprocess.run([self.cc, exe + ".o", api_obj, "-o", exe], check=True)
        self.cache[key] = exe
        return exe


def blank():
    walls = {(x, y): [y == 15, x == 15, y == 0, x == 0]
             for x in range(16) for y in range(16)}
    return walls


def closed():
    return {(x, y): [True] * 4 for x in range(16) for y in range(16)}


def open_edge(walls, x, y, d):
    dx, dy = sim.SHIFTS[d]
    walls[(x, y)][d] = False
    walls[(x + dx, y + dy)][(d + 2) % 4] = False


def corridor_l():
    """(0,0) north to (0,15), then east to (15,15)."""
    walls = closed()
    for y in range(15):
        open_edge(walls, 0, y, 0)
    for x in range(15):
        open_edge(walls, x, 15, 1)
    return walls


def edge_cases(builder):
    cases = []
    b = blank()
    cases.append(("package at start", b, [(0, 0), (15, 15)], True))
    cases.append(("duplicates", b, [(5, 5), (5, 5), (9, 2), (5, 5)], True))
    cases.append(("start duplicates", b, [(0, 0), (0, 0)], True))
    cases.append(("ten packages", b,
                  [(3, 4), (10, 2), (7, 12), (13, 9), (1, 14), (14, 1),
                   (8, 8), (0, 15), (15, 0), (6, 3)], True))
    cases.append(("out of order on corridor", corridor_l(),
                  [(5, 15), (0, 7)], True))
    cases.append(("package at drop", corridor_l(), [(15, 15), (0, 5)], True))
    cases.append(("template packages blank", b,
                  [(3, 4), (10, 2), (7, 12), (13, 9)], True))
    w = corridor_l()
    cases.append(("unreachable package", w, [(0, 3), (7, 7)], False))
    w = closed()
    for y in range(15):
        open_edge(w, 0, y, 0)
    cases.append(("unreachable drop", w, [(0, 3)], False))
    w = corridor_l()
    cases.append(("single package corridor", w, [(0, 10)], True))
    failures = 0
    stops = set()
    for name, walls, packages, expect in cases:
        try:
            res = sim.run(builder.build(packages), walls, packages)
            stops.add(res["dfs_stop"])
            if res["complete"] != expect:
                raise sim.Failure(f"expected complete={expect}, got {res}")
            print(f"PASS edge: {name}: complete={res['complete']} "
                  f"moves={res['moves']} turns={res['turns']} stop={res['dfs_stop']}")
        except Exception as exc:  # noqa: BLE001
            failures += 1
            print(f"FAIL edge: {name}: {exc}")
    # Condition A must be reachable in practice: a maze with a dead-end
    # branch that DFS has not explored when (15,15) is reached.
    w = corridor_l()
    open_edge(w, 0, 0, 1)  # side branch east of start, explored only later
    for x in range(1, 15):
        open_edge(w, x, 0, 1)
    try:
        res = sim.run(builder.build([(0, 4)]), w, [(0, 4)])
        if res["dfs_stop"] != "A" or not res["complete"]:
            raise sim.Failure(f"expected Condition A stop, got {res['dfs_stop']}")
        print(f"PASS edge: Condition A early stop: moves={res['moves']} turns={res['turns']}")
    except Exception as exc:  # noqa: BLE001
        failures += 1
        print(f"FAIL edge: Condition A early stop: {exc}")
    return failures


def reference_cases(reference, mazes, seeds):
    names = ["blank", "dead-end", "long-dead-end", "branching", "loop",
             "complex-branches", "multiple-loops", "reverse-targets"]
    for seed in range(1, seeds + 1):
        for suffix in ("", "-near", "-shuffle"):
            names.append(f"random-{seed}{suffix}")
    jobs = []
    for name in names:
        dump = subprocess.run([reference, "--dump-maze", name, mazes],
                              capture_output=True, text=True)
        if dump.returncode != 0:
            continue
        walls = {}
        for line in dump.stdout.splitlines():
            x, y, n, e, s, w = map(int, line.split())
            walls[(x, y)] = [n == 1, e == 1, s == 1, w == 1]
        for count in (2, 4, 6, 8, 10):
            out = subprocess.run([reference, "--case", name, str(count), "100000", mazes],
                                 capture_output=True, text=True)
            if out.returncode != 0:
                continue
            row = next(csv.DictReader(io.StringIO(out.stdout)))
            packages = [tuple(map(int, p.split(":")))
                        for p in row["package_coordinates"].split("|")]
            jobs.append((name, count, walls, packages, row))
    return jobs


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--api", required=True, help="directory with original API.h/API.c")
    parser.add_argument("--reference", help="experiment_original binary (strict build)")
    parser.add_argument("--mazes", default=os.path.join(HERE, "..", "..", "tests", "mazes"))
    parser.add_argument("--seeds", type=int, default=50)
    parser.add_argument("--cc", default="gcc")
    parser.add_argument("--csv", help="write one row per reference case to this file")
    parser.add_argument("--guided", action="store_true",
                        help="test the optional DFS_TARGET_GUIDED=1 variant")
    parser.add_argument("--main", default=MAIN_C,
                        help="C file to test (default submission/Main.c); any other "
                             "file is checked for completion only, not reference equality")
    parser.add_argument("--match-reference", action="store_true",
                        help="require moves/turns equal to the strict repo build "
                             "(only true with all DFS_* options set to 0)")
    parser.add_argument("--set", action="append", default=[], metavar="NAME=VALUE",
                        help="override a #define in the tested file (repeatable)")
    args = parser.parse_args()

    with tempfile.TemporaryDirectory() as work:
        builder = Builder(args.cc, args.api, work, args.guided, args.main, args.set)
        if not args.match_reference:
            # Main.c now uses the move-saving DFS options, so it no longer
            # equals the old strict repo build move for move; check rules
            # and completion only. --match-reference restores the old check
            # (e.g. with --set DFS_LAZY_END=0 ... for the frozen version).
            args.guided = True
        failures = edge_cases(builder)
        if args.reference:
            jobs = reference_cases(args.reference, args.mazes, args.seeds)
            for job in jobs:
                builder.build(job[3])

            def check(job):
                name, count, walls, packages, row = job
                try:
                    res = sim.run(builder.build(packages), walls, packages)
                except Exception as exc:  # noqa: BLE001
                    return f"{name}/{count}: {exc}", None
                if not args.guided:
                    want = (row["complete"] == "1", int(row["total_moves"]),
                            int(row["total_turns"]))
                    got = (res["complete"], res["moves"], res["turns"])
                    if want != got:
                        return f"{name}/{count}: reference {want} != submission {got}", res
                elif not res["complete"]:
                    return f"{name}/{count}: incomplete", res
                return None, res

            with ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as pool:
                results = list(pool.map(check, jobs))
            if args.csv:
                with open(args.csv, "w", newline="") as handle:
                    out = csv.writer(handle)
                    out.writerow(["maze", "package_count", "packages", "complete",
                                  "moves", "turns", "dfs_stop", "dfs_moves",
                                  "dfs_turns", "reference_moves", "reference_turns",
                                  "match"])
                    for job, (msg, res) in zip(jobs, results):
                        name, count, _, packages, row = job
                        pk = "|".join(f"{x}:{y}" for x, y in packages)
                        if res is None:
                            out.writerow([name, count, pk, "", "", "", "", "", "",
                                          row["total_moves"], row["total_turns"], 0])
                            continue
                        out.writerow([name, count, pk, int(res["complete"]), res["moves"],
                                      res["turns"], res["dfs_stop"], res["dfs_moves"],
                                      res["dfs_turns"], row["total_moves"],
                                      row["total_turns"], int(msg is None)])
            bad = [msg for msg, _ in results if msg]
            ok = [res for msg, res in results if not msg]
            for msg in bad[:20]:
                print("FAIL reference:", msg)
            failures += len(bad)
            if ok:
                n = len(ok)
                stop_a = sum(1 for r in ok if r["dfs_stop"] == "A")
                print(f"{'PASS' if not bad else 'DONE'} reference: {n}/{len(jobs)} cases "
                      f"{'identical to strict repo build' if not args.guided else 'complete (guided)'}; "
                      f"complete={sum(r['complete'] for r in ok)}; "
                      f"mean moves={sum(r['moves'] for r in ok) / n:.1f}; "
                      f"mean turns={sum(r['turns'] for r in ok) / n:.1f}; "
                      f"max moves={max(r['moves'] for r in ok)}; "
                      f"Condition A stops={stop_a}, B stops={n - stop_a}")
    print("ALL PASS" if failures == 0 else f"{failures} FAILURE(S)")
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
