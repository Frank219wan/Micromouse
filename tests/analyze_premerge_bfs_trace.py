#!/usr/bin/env python3
"""Turn acknowledged move traces into per-call BFS evidence.

The input is produced by the offline virtual MMS driver. It never feeds the
hidden maze back into the robot algorithm.
"""
import csv
import sys


def analyze(actions_file, checkpoints_file, label):
    with open(actions_file, newline="") as stream:
        actions = list(csv.DictReader(stream))
    with open(checkpoints_file, newline="") as stream:
        checkpoints = []
        for row in csv.reader(stream):
            if not row or row[0] != "CHECKPOINT":
                continue
            assert len(row) == 12, row
            checkpoints.append(tuple(map(int, row[1:])))
    assert checkpoints and actions
    seen = {(0, 0)}
    routes = []
    index = 0
    while index < len(actions):
        first = actions[index]
        if first["phase"] != "BFS":
            seen.add((int(first["to_x"]), int(first["to_y"])))
            index += 1
            continue
        start = index
        key = (first["package_due_before_move"], first["target_x"],
               first["target_y"])
        while index < len(actions):
            row = actions[index]
            if row["phase"] != "BFS" or (row["package_due_before_move"],
                row["target_x"], row["target_y"]) != key:
                break
            index += 1
        segment = actions[start:index]
        before_step = int(segment[0]["step"]) - 1
        after_step = int(segment[-1]["step"])
        before = next(c for c in reversed(checkpoints) if c[0] <= before_step)
        after = next((c for c in checkpoints if c[0] >= after_step), None)
        assert before[0] == before_step
        if after is not None:
            assert after[0] == after_step
        heading = before[3]
        turns = 0
        path = [(int(segment[0]["from_x"]), int(segment[0]["from_y"]))]
        newly_entered = []
        for row in segment:
            direction = int(row["direction"])
            turn = (direction - heading) % 4
            turns += min(turn, 4 - turn)
            heading = direction
            cell = (int(row["to_x"]), int(row["to_y"]))
            path.append(cell)
            if cell not in seen:
                newly_entered.append(cell)
            seen.add(cell)
        assert path[0] == (before[1], before[2])
        if after is not None:
            assert path[-1] == (after[1], after[2])
        fmt = lambda cells: "|".join(f"{x}:{y}" for x, y in cells)
        routes.append({
            "algorithm": label, "route": len(routes) + 1,
            "first_step": before_step + 1, "last_step": after_step,
            "start": fmt(path[:1]), "start_heading": before[3],
            "mission_target": f"{key[1]}:{key[2]}",
            "actual_goal": fmt(path[-1:]), "moves": len(segment),
            "turns_from_path": turns, "path": fmt(path),
            "newly_entered_cells": fmt(newly_entered),
            "stack_before": before[4], "stack_after": after[4] if after else "",
            "visited_before": before[5], "visited_after": after[5] if after else "",
            "frontiers_before": before[6],
            "frontiers_after": after[6] if after else "",
            "known_open_before": before[7],
            "known_open_after": after[7] if after else "",
            "package_index_before": before[8],
            "package_index_after": after[8] if after else "",
            "bfs_routes_after": after[9] if after else "",
            "dfs_restarts_after": after[10] if after else "",
        })
    return routes


if __name__ == "__main__":
    if len(sys.argv) != 4:
        raise SystemExit("usage: analyze_premerge_bfs_trace.py ACTIONS CHECKPOINTS LABEL")
    result = analyze(*sys.argv[1:])
    writer = csv.DictWriter(sys.stdout, fieldnames=result[0], lineterminator="\n")
    writer.writeheader()
    writer.writerows(result)
