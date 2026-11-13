"""Exercise the production C executable through the real Task 1 API protocol."""
import subprocess
import sys
import threading


SHIFTS = ((0, 1), (1, 0), (0, -1), (-1, 0))


def edges(*undirected):
    result = set()
    for a, b in undirected:
        result.add((a, b))
        result.add((b, a))
    return result


def run_case(executable, args, passages, *, crash_first_move=False):
    process = subprocess.Popen(
        [executable, *args], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
        stderr=subprocess.PIPE, text=True, bufsize=1,
    )
    timer = threading.Timer(10, process.kill)
    timer.start()
    x = y = heading = moves = wall_commands = 0
    try:
        for command_count, line in enumerate(process.stdout):
            assert command_count < 5000, "too many protocol commands"
            parts = line.strip().split()
            assert parts, "empty stdout command"
            command = parts[0]
            reply = None
            if command in ("mazeWidth", "mazeHeight"):
                reply = "16"
            elif command in ("wallFront", "wallLeft", "wallRight"):
                offset = {"wallFront": 0, "wallLeft": -1, "wallRight": 1}[command]
                direction = (heading + offset) % 4
                dx, dy = SHIFTS[direction]
                reply = ("false" if ((x, y), (x + dx, y + dy)) in passages
                         else "true")
            elif command in ("turnLeft", "turnRight"):
                heading = (heading + (-1 if command == "turnLeft" else 1)) % 4
                reply = "ack"
            elif command == "moveForward":
                if crash_first_move:
                    crash_first_move = False
                    reply = "crash"
                else:
                    dx, dy = SHIFTS[heading]
                    assert ((x, y), (x + dx, y + dy)) in passages
                    x += dx
                    y += dy
                    moves += 1
                    reply = "ack"
            elif command in ("setWall", "clearWall"):
                assert len(parts) == 4 and parts[3] in "nesw", line
                wall_commands += 1
            elif command == "setColor":
                assert len(parts) == 4 and parts[3] == "g", line
            else:
                raise AssertionError(f"unexpected stdout command: {line!r}")
            if reply is not None:
                process.stdin.write(reply + "\n")
                process.stdin.flush()
        code = process.wait(timeout=2)
        stderr = process.stderr.read()
        assert wall_commands > 0
        return code, (x, y), moves, stderr
    finally:
        timer.cancel()
        if process.poll() is None:
            process.kill()
            process.wait()
        for stream in (process.stdin, process.stdout, process.stderr):
            if not stream.closed:
                stream.close()


exe = sys.argv[1]
path = [((0, y), (0, y + 1)) for y in range(15)]
path += [((x, 15), (x + 1, 15)) for x in range(15)]
code, position, moves, output = run_case(
    exe, ["0", "1", "15", "15"], edges(*path))
assert (code, position, moves) == (0, (15, 15), 30), output
assert "status=1" in output and "packages=2/2" in output and "drop=1" in output

fork = edges(((0, 0), (0, 1)), ((0, 0), (1, 0)))
code, position, moves, output = run_case(
    exe, ["1", "0", "0", "1"], fork)
assert (code, position, moves) == (0, (0, 0), 4), output
assert "status=2" in output and "packages=1/2" in output and "drop=0" in output

code, position, moves, output = run_case(
    exe, [], edges(((0, 0), (0, 1))), crash_first_move=True)
assert (code, position, moves) == (1, (0, 0), 0), output
assert "status=3" in output and "position=(0,0)" in output
print("PASS: 3 integrated protocol cases (ordered packages, deferred revisit, crash)")
