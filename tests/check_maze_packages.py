"""Offline-only .num maze and ordered-package validator; never linked to mouse code."""
import argparse
from collections import deque
from pathlib import Path

SIZE = 16
STEPS = ((0, 1), (1, 0), (0, -1), (-1, 0))  # N E S W


def load_num(path: Path):
    cells = {}
    lines = path.read_text(encoding="utf-8").splitlines()
    for number, line in enumerate(lines, 1):
        fields = line.split()
        if len(fields) != 6:
            raise ValueError(f"line {number}: expected X Y N E S W")
        try:
            x, y, *walls = map(int, fields)
        except ValueError as exc:
            raise ValueError(f"line {number}: non-integer field") from exc
        if not (0 <= x < SIZE and 0 <= y < SIZE) or (x, y) in cells:
            raise ValueError(f"line {number}: duplicate or invalid coordinate ({x},{y})")
        if any(wall not in (0, 1) for wall in walls):
            raise ValueError(f"line {number}: walls must be 0 or 1")
        cells[x, y] = tuple(walls)
    if len(cells) != SIZE * SIZE:
        raise ValueError(f"expected 256 distinct cells, found {len(cells)}")
    for (x, y), walls in cells.items():
        for d, (dx, dy) in enumerate(STEPS):
            neighbor = (x + dx, y + dy)
            if neighbor not in cells:
                if walls[d] != 1:
                    raise ValueError(f"outer boundary open at ({x},{y}) direction {d}")
            elif walls[d] != cells[neighbor][(d + 2) % 4]:
                raise ValueError(f"asymmetric wall at ({x},{y}) direction {d}")
    return cells


def reachable(cells):
    seen = {(0, 0)}
    queue = deque([(0, 0)])
    while queue:
        x, y = queue.popleft()
        for d, (dx, dy) in enumerate(STEPS):
            next_cell = (x + dx, y + dy)
            if cells[x, y][d] == 0 and next_cell not in seen:
                seen.add(next_cell)
                queue.append(next_cell)
    return seen


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("maze", type=Path)
    parser.add_argument("coordinates", type=int, nargs="*", metavar="X/Y")
    args = parser.parse_args()
    if len(args.coordinates) % 2:
        parser.error("package coordinates must be X Y pairs")
    try:
        cells = load_num(args.maze)
        locations = [(args.coordinates[i], args.coordinates[i + 1])
                     for i in range(0, len(args.coordinates), 2)]
        for index, location in enumerate(locations, 1):
            if location not in cells:
                raise ValueError(f"package #{index} out of bounds: {location}")
        seen = reachable(cells)
    except (OSError, ValueError) as exc:
        parser.exit(2, f"INVALID MAZE/CONFIGURATION: {exc}\n")
    print(f"FORMAT VALID: {len(cells)} cells, symmetric walls, enclosed boundary")
    print(f"REACHABLE: {len(seen)}/{SIZE * SIZE} cells from (0,0)")
    print(f"DROP-OFF (15,15): {'REACHABLE' if (15, 15) in seen else 'UNREACHABLE'}")
    first_unreachable = None
    for index, location in enumerate(locations, 1):
        ok = location in seen
        print(f"PACKAGE #{index} {location}: {'REACHABLE' if ok else 'UNREACHABLE'}")
        if not ok and first_unreachable is None:
            first_unreachable = (index, location)
    if first_unreachable:
        print(f"FIRST UNREACHABLE PACKAGE: #{first_unreachable[0]} {first_unreachable[1]}")
    if first_unreachable or (15, 15) not in seen:
        raise SystemExit(1)
    print("VALID TEST CONFIGURATION: all packages and drop-off reachable")


if __name__ == "__main__":
    main()
