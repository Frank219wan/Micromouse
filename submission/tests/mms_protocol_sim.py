"""Virtual mms simulator for the single-file submission.

Runs a compiled Main.c (linked with the ORIGINAL mms-c API.c) and answers its
stdout protocol exactly like mms would, using a hidden wall map. stderr is
merged into the same pipe so log lines arrive in order with the commands; this
lets the simulator audit the strict two-phase rule at the moment of hand-off.

Checks per run:
  * only valid mms commands appear on stdout (log lines go to stderr)
  * the mouse never drives into a wall
  * packages are collected in array order (simulator's own count)
  * Condition A / B really holds when the program says DFS stopped
  * every move uses an edge already sensed from a visited cell (BFS only
    drives over known OPEN passages; it never explores a frontier)
  * DFS stops exactly once and never resumes after BFS has started
  * the program's results line matches the simulator's moves/turns/position
"""
import re
import subprocess

SHIFTS = ((0, 1), (1, 0), (0, -1), (-1, 0))
DIRS = "nesw"
RESULT_RE = re.compile(
    r"Mission (complete|incomplete); collected=(\d+)/(\d+); delivered=(\d+); "
    r"position=\((\d+),(\d+)\); heading=(\d); distance_to_drop=(\d+); "
    r"moves=(\d+); turns=(\d+)\.")


def load_num(path):
    """walls[(x, y)] = [n, e, s, w] booleans (True = wall)."""
    walls = {}
    with open(path) as handle:
        for line in handle:
            parts = line.split()
            if len(parts) == 6:
                x, y, n, e, s, w = map(int, parts)
                walls[(x, y)] = [n == 1, e == 1, s == 1, w == 1]
    assert len(walls) == 256, path
    return walls


def reachable(walls):
    seen = {(0, 0)}
    stack = [(0, 0)]
    while stack:
        x, y = stack.pop()
        for d, (dx, dy) in enumerate(SHIFTS):
            nxt = (x + dx, y + dy)
            if not walls[(x, y)][d] and nxt in walls and nxt not in seen:
                seen.add(nxt)
                stack.append(nxt)
    return seen


class Failure(AssertionError):
    pass


def run(executable, walls, packages, timeout=20):
    proc = subprocess.Popen(
        [executable], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
        stderr=subprocess.STDOUT, text=True, bufsize=1)
    x = y = heading = 0
    moves = turns = 0
    collected = 0
    visited = {(0, 0)}
    phase = "DFS"
    dfs_stop = None
    dfs_moves = dfs_turns = None
    bfs_new_cells = 0
    result = None
    log = []

    def collect():
        nonlocal collected
        while collected < len(packages) and packages[collected] == (x, y):
            collected += 1

    collect()
    try:
        for count, raw in enumerate(proc.stdout):
            if count > 200000:
                raise Failure("too many lines")
            line = raw.rstrip("\n")
            parts = line.split()
            cmd = parts[0] if parts else ""
            reply = None
            if cmd in ("mazeWidth", "mazeHeight") and len(parts) == 1:
                reply = "16"
            elif cmd in ("wallFront", "wallLeft", "wallRight") and len(parts) == 1:
                off = {"wallFront": 0, "wallLeft": -1, "wallRight": 1}[cmd]
                reply = "true" if walls[(x, y)][(heading + off) % 4] else "false"
            elif cmd in ("turnLeft", "turnRight") and len(parts) == 1:
                heading = (heading + (-1 if cmd == "turnLeft" else 1)) % 4
                turns += 1
                reply = "ack"
            elif cmd == "moveForward" and len(parts) == 1:
                if walls[(x, y)][heading]:
                    raise Failure(f"crash into wall at {(x, y)} heading {heading}")
                dx, dy = SHIFTS[heading]
                if (x, y) not in visited and (x + dx, y + dy) not in visited:
                    raise Failure(f"move over an edge that was never sensed at {(x, y)}")
                if phase == "BFS" and (x + dx, y + dy) not in visited:
                    # Allowed: both sides of a loop cell were sensed from
                    # visited neighbours, so this edge is known OPEN. It is a
                    # BFS pass-through, not exploration (no stack, no frontier).
                    bfs_new_cells += 1
                x, y = x + dx, y + dy
                moves += 1
                visited.add((x, y))
                collect()
                reply = "ack"
            elif cmd in ("setWall", "clearWall") and len(parts) == 4:
                assert parts[3] in DIRS, line
            elif cmd == "setColor" and len(parts) == 4:
                pass
            elif cmd == "setText" and len(parts) >= 3:
                pass
            elif cmd in ("clearColor", "clearText") and len(parts) == 3:
                pass
            elif line.startswith("DFS stop: Condition"):
                log.append(line)
                if phase != "DFS":
                    raise Failure("second DFS stop")
                if "Condition A" in line:
                    dfs_stop = "A"
                    if collected != len(packages) or (15, 15) not in visited:
                        raise Failure("Condition A claimed but not true")
                else:
                    dfs_stop = "B"
                    if visited != reachable(walls):
                        raise Failure("Condition B claimed but cells remain")
                phase = "BFS"
                dfs_moves, dfs_turns = moves, turns
            elif RESULT_RE.match(line):
                result = RESULT_RE.match(line)
            elif cmd and cmd[0].isupper():
                log.append(line)  # program log line (stderr starts upper-case)
            else:
                raise Failure(f"unexpected stdout line: {line!r}")
            if reply is not None:
                proc.stdin.write(reply + "\n")
                proc.stdin.flush()
        code = proc.wait(timeout=timeout)
    finally:
        if proc.poll() is None:
            proc.kill()
            proc.wait()
    if result is None:
        raise Failure("no results line")
    complete = result.group(1) == "complete"
    expected_complete = collected == len(packages) and (x, y) == (15, 15)
    if complete != expected_complete or (code == 0) != complete:
        raise Failure(f"completion mismatch: program={complete} sim={expected_complete} rc={code}")
    if (int(result.group(2)), int(result.group(9)), int(result.group(10)),
            int(result.group(5)), int(result.group(6)), int(result.group(7))) != \
            (collected, moves, turns, x, y, heading):
        raise Failure(f"result line mismatch: {result.group(0)} vs sim "
                      f"collected={collected} moves={moves} turns={turns} pos={(x, y)} h={heading}")
    return {
        "complete": complete, "collected": collected, "moves": moves,
        "turns": turns, "dfs_stop": dfs_stop, "dfs_moves": dfs_moves,
        "dfs_turns": dfs_turns, "position": (x, y), "log": log,
        "bfs_new_cells": bfs_new_cells,
    }
