"""Validate production wall display, pose and ordered inputs against .num fixtures."""
import json
from pathlib import Path
import re
import subprocess
import sys
import threading

ROOT = Path(__file__).resolve().parents[1]
EXE = Path(sys.argv[1]).resolve()
SHIFTS = ((0, 1), (1, 0), (0, -1), (-1, 0))
SCENARIOS = json.loads((ROOT / 'examples/member1/scenarios.json').read_text())


def run(name, maze_name, packages, cap=None, file=None):
    walls = {}
    for line in (ROOT / maze_name).read_text().splitlines():
        x, y, *edges = map(int, line.split())
        walls[x, y] = edges
    assert len(walls) == 256
    args = ([] if cap is None else ["--max-moves", str(cap)])
    args += (["--packages-file", str(ROOT / file)] if file else
             [str(value) for pos in packages for value in pos])
    process = subprocess.Popen([str(EXE), *args], stdin=subprocess.PIPE,
                               stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                               text=True)
    timer = threading.Timer(15, process.kill)
    timer.start()
    x = y = heading = moves = turns = collected = 0
    trace = []
    visited = {(0, 0)}
    while collected < len(packages) and (x, y) == tuple(packages[collected]):
        collected += 1
    wall_commands = 0
    try:
        for count, line in enumerate(process.stdout):
            assert count < 20000, "Protocol did not terminate"
            parts = line.split()
            assert parts, "Empty protocol command"
            command = parts[0]
            reply = None
            if command in ("mazeWidth", "mazeHeight"):
                reply = "16"
            elif command in ("wallFront", "wallLeft", "wallRight"):
                offset = {"wallFront": 0, "wallLeft": -1, "wallRight": 1}[command]
                reply = "true" if walls[x, y][(heading + offset) % 4] else "false"
            elif command in ("turnLeft", "turnRight"):
                heading = (heading + (-1 if command == "turnLeft" else 1)) % 4
                turns += 1
                reply = "ack"
            elif command == "moveForward":
                assert not walls[x, y][heading], "Attempted to cross a real wall"
                assert cap is None or moves < cap, "Exceeded physical move limit"
                dx, dy = SHIFTS[heading]
                x, y = x + dx, y + dy
                assert 0 <= x < 16 and 0 <= y < 16
                moves += 1
                trace.append([x, y])
                visited.add((x, y))
                while collected < len(packages) and (x, y) == tuple(packages[collected]):
                    collected += 1
                reply = "ack"
            elif command in ("setWall", "clearWall", "setColor"):
                assert len(parts) == 4
                cx, cy = int(parts[1]), int(parts[2])
                assert 0 <= cx < 16 and 0 <= cy < 16
                if command in ("setWall", "clearWall"):
                    direction = "nesw".index(parts[3])
                    assert bool(walls[cx, cy][direction]) == (command == "setWall"), line
                    wall_commands += 1
                else:
                    assert (cx, cy) in visited and parts[3] == "g", line
            else:
                raise AssertionError(f"Unexpected command: {line!r}")
            if reply is not None:
                process.stdin.write(reply + "\n")
                process.stdin.flush()
        code = process.wait(timeout=2)
        output = process.stderr.read()
        summary = output.strip().splitlines()[-1]
        assert f"position=({x},{y}) heading={heading}" in summary, summary
        assert f"packages={collected}/{len(packages)}" in summary, summary
        assert f"total moves={moves} " in summary, summary
        assert f"total turns={turns} " in summary, summary
        if cap is None:
            assert code == 0 and (x, y) == (15, 15), summary
            assert collected == len(packages) and "complete=1" in summary
        else:
            assert code == 1
            if name == "unreachable":
                assert moves < cap and "Mission status=5" in summary
            else:
                assert moves == cap and "Mission status=4" in summary
        return {"name": name, "maze": maze_name, "args": args,
                "exit_code": code, "position": [x, y], "heading": heading,
                "moves": moves, "turns": turns, "packages_collected": collected,
                "package_count": len(packages), "summary": summary,
                "trace": trace, "wall_commands_checked": wall_commands}
    finally:
        timer.cancel()
        if process.poll() is None:
            process.kill()
            process.wait()
        for stream in (process.stdin, process.stdout, process.stderr):
            if not stream.closed:
                stream.close()


results = []
for scenario in SCENARIOS:
    result = run(scenario["name"], scenario["maze"], scenario["packages"], file=scenario["file"])
    results.append(result)
    print("PASS:", result["name"], result["summary"], "wall commands", result["wall_commands_checked"])
# Error path: no attempt to move through a wall or exceed the budget.
results.append(run("limit-3", "tests/mazes/dead-end.num", [(1, 0), (0, 1)], cap=3))
results.append(run("unreachable", "tests/mazes/dead-end.num", [(1, 1)], cap=200))
if len(sys.argv) > 2:
    Path(sys.argv[2]).write_text(json.dumps(results, ensure_ascii=False, indent=2) + "\n")
