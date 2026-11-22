import csv
import subprocess
import sys

binary, mazes = sys.argv[1:]
for maze, packages in (("random-2027-near", 4), ("random-31013-shuffle", 6)):
    output = subprocess.check_output(
        [binary, "--case", maze, str(packages), "4096", mazes], text=True)
    row = next(csv.DictReader(output.splitlines()))
    assert row["complete"] == "1" and int(row["collected"]) == packages
    assert (row["final_x"], row["final_y"]) == ("15", "15")
    assert int(row["dynamic_bfs_routes"]) >= 2
    assert int(row["dynamic_dfs_restarts"]) >= 2
    assert row["backtrack_then_bfs"] == "1"
    assert int(row["dfs_moves"]) + int(row["bfs_moves"]) == int(row["total_moves"])
    assert int(row["dfs_turns"]) + int(row["bfs_turns"]) == int(row["total_turns"])
print("PASS: multiple DFS/BFS switches, shared pose, package order, counters")
