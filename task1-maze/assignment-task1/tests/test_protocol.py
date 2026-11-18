"""Test the real C process against a minimal MMS stdin/stdout peer (no GUI)."""
import subprocess
import sys
import threading

case_count = 0

def run_case(executable, expected, exit_code, *, final_newline=True,
             expected_display=None):
    global case_count
    process = subprocess.Popen(
        [executable], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
        stderr=subprocess.PIPE, text=True,
    )
    # Kill a process that forgets to flush or waits for a display command reply.
    timer = threading.Timer(5, process.kill)
    timer.start()
    index = 0
    error = None
    display = []
    try:
        for line in process.stdout:
            command = line.strip()
            if command.startswith(("setWall ", "clearWall ", "setColor ")):
                display.append(command)
                continue  # These commands deliberately receive no response.
            if index >= len(expected) or command != expected[index][0]:
                error = f"unexpected command {command!r}, at request {index}"
                process.kill()
                break
            response = expected[index][1]
            index += 1
            if response is None:
                process.stdin.close()  # Simulator disconnects.
            else:
                complete = final_newline or index != len(expected)
                process.stdin.write(response + ("\n" if complete else ""))
                process.stdin.flush()
                if not complete:
                    process.stdin.close()  # Disconnect halfway through a reply.
        code = process.wait(timeout=5)
        stderr = process.stderr.read()
        assert error is None, error
        assert code == exit_code, (code, exit_code, stderr)
        assert index == len(expected), (index, len(expected), stderr)
        if expected_display is not None:
            assert display == expected_display, display
        case_count += 1
    finally:
        timer.cancel()
        if process.poll() is None:
            process.kill()
            process.wait()
        for stream in (process.stdin, process.stdout, process.stderr):
            if not stream.closed:
                stream.close()


demo, motion = sys.argv[1:]
dimensions = [("mazeWidth", "16"), ("mazeHeight", "16")]
sense_start = [("wallFront", "false"), ("wallLeft", "true"), ("wallRight", "true")]
run_case(demo, dimensions + sense_start, 0, expected_display=[
    "clearWall 0 0 n", "setWall 0 0 e", "setWall 0 0 s",
    "setWall 0 0 w", "setColor 0 0 g",
])
run_case(demo, [("mazeWidth", "8")], 1)
run_case(demo, dimensions + [("wallFront", "invalid")], 1)
run_case(demo, dimensions + [("wallFront", None)], 1)
run_case(demo, dimensions + [("wallFront", "false"), ("wallLeft", "false"),
                             ("wallRight", "true")], 1)  # Open exterior edge.
run_case(motion, sense_start + [("moveForward", "crash")], 2)
run_case(motion, sense_start + [("moveForward", "ack"), ("turnRight", "error")], 3)
motion_until_left = sense_start + [
    ("moveForward", "ack"), ("turnRight", "ack"),
    ("wallFront", "false"), ("wallLeft", "true"),
    ("wallRight", "false"), ("moveForward", "ack"),
]
run_case(motion, motion_until_left + [("turnLeft", "ack")], 0)
# Malformed replies must never be accepted as successful movement.
for bad_ack in ("ack\rgarbage", "ack\0garbage", "a" * 80):
    run_case(motion, sense_start + [("moveForward", bad_ack)], 2)
run_case(motion, sense_start + [("moveForward", "ack")], 2,
         final_newline=False)
run_case(demo, [(command, response + "\r")
                for command, response in dimensions + sense_start], 0)
# Starter API 的读数错误不能退化为“无墙”，动作错误不能修改朝向。
run_case(demo, [("mazeWidth", "16"), ("mazeHeight", "8")], 1)
run_case(demo, [("mazeWidth", "sixteen")], 1)
run_case(demo, [("mazeWidth", "999999999999999999999999999999")], 1)
run_case(motion, [("wallFront", "false"), ("wallLeft", "invalid")], 1)
run_case(motion, [("wallFront", "false"), ("wallLeft", "true"),
                  ("wallRight", "invalid")], 1)
run_case(motion, sense_start + [("moveForward", None)], 2)
run_case(motion, motion_until_left + [("turnLeft", "error")], 6)
run_case(motion, motion_until_left + [("turnLeft", None)], 6)
print(f"PASS: {case_count} protocol cases, including API errors and pose synchronization")
