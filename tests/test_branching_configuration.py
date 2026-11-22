"""Offline oracle and virtual-MMS regression for the Branching package configuration."""

import csv
import subprocess
import sys
import tempfile
from pathlib import Path


OLD = (15, 15, 15, 8, 14, 6, 9, 9, 8, 8, 9, 5, 8, 4, 3, 7)
VALID = (0, 1, 4, 2, 10, 2, 15, 1, 15, 5, 15, 8, 15, 11, 15, 14)


def run(*args):
    return subprocess.run([str(arg) for arg in args], capture_output=True,
                          text=True, check=False, timeout=30)


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def virtual_result(binary, maze, packages):
    result = run(binary, "--custom", "branching", 4096, maze.parent, *packages)
    require(result.returncode == 0, f"virtual run failed: {result.stderr}")
    rows = list(csv.DictReader(result.stdout.splitlines()))
    require(len(rows) == 1, f"expected one CSV result: {result.stdout}")
    return rows[0]


def main():
    original, dynamic, maze = Path(sys.argv[1]), Path(sys.argv[2]), Path(sys.argv[3])
    checker = Path(__file__).with_name("check_maze_packages.py")

    invalid = run(sys.executable, checker, maze, *OLD)
    require(invalid.returncode == 1 and
            "FIRST UNREACHABLE PACKAGE: #3 (14, 6)" in invalid.stdout,
            f"old package set not rejected correctly: {invalid.stdout} {invalid.stderr}")
    valid = run(sys.executable, checker, maze, *VALID)
    require(valid.returncode == 0 and
            "REACHABLE: 34/256" in valid.stdout and
            "VALID TEST CONFIGURATION" in valid.stdout,
            f"new package set not accepted correctly: {valid.stdout} {valid.stderr}")

    # The checker must reject malformed reciprocal walls, independently of the robot.
    with tempfile.TemporaryDirectory() as tmp:
        broken = Path(tmp) / "asymmetric.num"
        lines = maze.read_text().splitlines()
        fields = lines[0].split()
        fields[2] = "1" if fields[2] == "0" else "0"
        lines[0] = " ".join(fields)
        broken.write_text("\n".join(lines) + "\n")
        malformed = run(sys.executable, checker, broken)
        require(malformed.returncode == 2 and
                "asymmetric wall" in malformed.stderr,
                f"asymmetric maze not rejected: {malformed.stderr}")

    for name, binary, old_moves, old_bfs, new_dfs, new_bfs in (
            ("Original", original, 66, 0, 36, 0),
            ("Dynamic", dynamic, 43, 8, 25, 11)):
        old = virtual_result(binary, maze, OLD)
        require((old["complete"], old["collected"], old["total_moves"],
                 old["bfs_moves"], old["final_visited"], old["final_frontiers"]) ==
                ("0", "2", str(old_moves), str(old_bfs), "34", "0"),
                f"{name} old package regression: {old}")
        new = virtual_result(binary, maze, VALID)
        require((new["complete"], new["collected"], new["dfs_moves"],
                 new["bfs_moves"], new["total_moves"], new["total_turns"],
                 new["final_x"], new["final_y"]) ==
                ("1", "8", str(new_dfs), str(new_bfs), "36", "12", "15", "15"),
                f"{name} valid package regression: {new}")
        print(f"PASS {name}: invalid 2/8, valid 8/8, 36 moves, 12 turns")
    print("PASS offline oracle: 34 reachable, #3 first unreachable, symmetry checked")


if __name__ == "__main__":
    main()
