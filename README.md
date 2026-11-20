# Micromouse

ERA213 Data Structure Assignment

- Member 1: Maze Representation
- Member 2: DFS + Stack
- Member 3: BFS + Queue

## Full mission integration

`Main.c` is the sole production entry point. `Mission.c` creates one `Maze`, runs DFS, and passes its map, ordered package progress, and cumulative action counts to BFS. The canonical Maze, MMS motion layer, and BFS are in `task1-maze/assignment-task1/`; the canonical simulator API is in `task1-maze/mms-c-master/`. Package pickup is currently virtual because the MMS starter API has no pickup command.

```sh
clang -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -I. \
  -Itask1-maze/assignment-task1 -Itask1-maze/mms-c-master \
  task1-maze/mms-c-master/API.c task1-maze/assignment-task1/maze.c \
  task1-maze/assignment-task1/mms.c task1-maze/assignment-task1/task3_bfs.c \
  MazeDfs.c Mission.c Main.c -o micromouse
```

In CLion, open this repository and build the `micromouse` target. For all tests, configure CMake and run CTest:

```sh
cmake -S . -B build-full
cmake --build build-full
ctest --test-dir build-full --output-on-failure
```

In mms.app, use this repository as the mouse algorithm directory and the `clang` command above as Build Command. Run Command examples are `./micromouse`, `./micromouse 1 0 0 1`, and `./micromouse --max-moves 200 1 0 0 1`. Coordinate pairs are ordered packages. The move limit counts acknowledged forward moves across DFS and BFS. The program writes MMS commands only to stdout and prints its summary to stderr.

See [full mission notes](docs/FullMission.md), [historical Task 1/2 integration notes](docs/Task2.md), and [Member 3's BFS notes](task1-maze/assignment-task1/TASK3_BFS.md). The old Task 2 implementation under `tests/legacy/` remains for regression tests only. Member 1's demo and starter entry points remain in their original directories but are excluded from the formal `micromouse` target.

## Member 1 input and MMS verification

See [Member 1 handoff](docs/member1/README.md) for validated package input,
shared-map interfaces, paired MMS fixtures, screenshots, and reproduction commands.
The existing coordinate arguments remain supported; `--check-input` verifies the
input without talking to MMS, and `--packages-file PATH` optionally reads ordered
`x y` lines. See [input details](docs/member1/INPUT.md).
