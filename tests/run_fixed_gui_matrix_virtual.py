#!/usr/bin/env python3
"""Virtual MMS matrix using exactly the five documented GUI configurations."""
import csv
import json
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
BASE = (ROOT / "../Micromouse-dynamic-experiment/build-dynamic").resolve()
FINAL = ROOT / "build-final"
SETS = json.loads((ROOT / "examples/member1/scenarios.json").read_text())


def fixture(name):
    value = next(s for s in SETS if s["name"] == name)
    return [tuple(p) for p in value["packages"]]


SCENARIOS = [
    ("blank", ROOT / "tests/mazes/blank.num", fixture("blank-2")),
    ("branching", ROOT / "tests/mazes/branching.num", fixture("branching-6")),
    ("long-dead-end", ROOT / "tests/mazes/long-dead-end.num",
     fixture("long-dead-end-10")),
    ("complex-branches", FINAL / "gui-mazes/complex-branches.num",
     [(15, 15), (15, 8), (14, 6), (15, 2), (15, 0),
      (12, 1), (10, 1), (4, 5)]),
    ("random-71008", FINAL / "gui-mazes/random-71008.num",
     [(15, 0), (13, 13)]),
]
BINARIES = {
    "Original": BASE / "experiment_original",
    "Current Dynamic": BASE / "experiment_dynamic",
    "Integrated Dynamic": FINAL / "experiment_dynamic",
}


def main():
    rows = []
    for name, maze_path, packages in SCENARIOS:
        coords = [str(v) for point in packages for v in point]
        subprocess.run([sys.executable, str(ROOT / "tests/check_maze_packages.py"),
                        str(maze_path), *coords],
                       check=True, capture_output=True, text=True)
        for algorithm, executable in BINARIES.items():
            process = subprocess.run(
                [str(executable), "--custom", name, "4096",
                 str(ROOT / "tests/mazes"), *coords],
                check=True, capture_output=True, text=True)
            result = list(csv.DictReader(process.stdout.splitlines()))
            assert len(result) == 1
            row = result[0]
            assert row["package_coordinates"] == "|".join(
                f"{x}:{y}" for x, y in packages)
            rows.append({"algorithm": algorithm, "maze_file": str(maze_path),
                         **row})
            print(name, algorithm, row["complete"], row["total_moves"],
                  row["total_turns"], flush=True)
    out = ROOT / "docs/data/team-integration/fixed-gui-config-virtual.csv"
    with out.open("w", newline="") as file:
        writer = csv.DictWriter(file, rows[0].keys(), lineterminator="\n")
        writer.writeheader()
        writer.writerows(rows)


if __name__ == "__main__":
    main()
