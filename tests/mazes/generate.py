"""Generate enclosed 16x16 .num mazes for real MMS GUI checks."""
from pathlib import Path

SIZE = 16
DX = (0, 1, 0, -1)
DY = (1, 0, -1, 0)
N, E, S, W = range(4)


def make_file(name, edges):
    walls = [[[1] * 4 for _ in range(SIZE)] for _ in range(SIZE)]
    for x, y, direction in edges:
        nx, ny = x + DX[direction], y + DY[direction]
        assert 0 <= nx < SIZE and 0 <= ny < SIZE
        walls[y][x][direction] = 0
        walls[ny][nx][(direction + 2) % 4] = 0
    lines = []
    for y in range(SIZE):
        for x in range(SIZE):
            lines.append(f"{x} {y} {' '.join(map(str, walls[y][x]))}\n")
    Path(__file__).with_name(name).write_text(''.join(lines), encoding='ascii')


main_route = [(x, 0, E) for x in range(15)] + [(15, y, N) for y in range(15)]
make_file('dead-end.num', [(0, 0, N)] + main_route)
make_file('long-dead-end.num', [(0, y, N) for y in range(15)] + main_route)
make_file('branching.num',
          [(0, 0, N), (0, 1, N)] +
          [(x, 1, E) for x in range(15)] +
          [(15, y, N) for y in range(1, 15)] +
          [(4, 1, N), (10, 1, N)])
make_file('loop.num',
          [(0, 0, N), (0, 1, E), (1, 1, S), (1, 0, W)] +
          [(x, 0, E) for x in range(1, 15)] +
          [(15, y, N) for y in range(15)])
