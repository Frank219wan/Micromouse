"""Run the production parser; input errors must emit no MMS commands."""
from pathlib import Path
import subprocess
import sys
import tempfile

exe = sys.argv[1]
cases = 0


def check(args, expected=(), valid=True):
    global cases
    p = subprocess.run([exe, "--check-input", *args], input="",
                       capture_output=True, text=True, timeout=3)
    assert p.stdout == "", p.stdout  # stdin/stdout remain the MMS channel.
    assert p.returncode == (0 if valid else 2), p.stderr
    if valid:
        actual = [s for s in p.stderr.splitlines() if s.startswith("Package[")]
        assert actual == [f"Package[{i}]=({x},{y})"
                          for i, (x, y) in enumerate(expected)], p.stderr
        assert f"packages={len(expected)} " in p.stderr
    cases += 1
    return p.stderr


check([])
for n in (2, 4, 6, 8, 10, 256):
    positions = [(i % 16, (i * 7) % 16) for i in range(n)]
    check([str(v) for p in positions for v in p], positions)
check(["15", "15", "0", "0", "15", "15"], [(15, 15), (0, 0), (15, 15)])
assert "max_moves=0" in check(["--max-moves", "0"])
for args in (["1"], ["16", "0"], ["-1", "0"], ["1x", "0"],
             [" 1", "0"], ["+1", "0"], ["--unknown"],
             ["--max-moves"], ["--max-moves", "-1"],
             ["--max-moves", "99999999999999999999999999"],
             ["--max-moves", "1", "--max-moves", "2"],
             ["0", "0"] * 257):
    check(args, valid=False)

# Normal Run must reject malformed input before the first MMS command too.
for args in (["16", "0"], ["--max-moves", "-1"], ["0"]):
    p = subprocess.run([exe, *args], input="", capture_output=True,
                       text=True, timeout=3)
    assert p.returncode == 2 and p.stdout == "", (args, p.stdout, p.stderr)
    cases += 1

with tempfile.TemporaryDirectory() as directory:
    file = Path(directory) / "ordered packages.txt"
    file.write_bytes(b"# order matters\r\n15 15\r\n\r\n0 0 # second\r\n15 15")
    check(["--packages-file", str(file)], [(15, 15), (0, 0), (15, 15)])
    check(["--packages-file", str(file), "0", "0"], valid=False)
    for bad in (b"1\n", b"1 2 3\n", b"16 0\n", b"0 0\x00hidden",
                b"#" + b"a" * 300, b"-1 0\n", b"0 0\n" * 257):
        file.write_bytes(bad)
        check(["--packages-file", str(file)], valid=False)
    file.write_text("")
    check(["--packages-file", str(file)])
    check(["--packages-file", str(file) + ".missing"], valid=False)

print(f"PASS: {cases} package input cases; order preserved; stdout clean")
