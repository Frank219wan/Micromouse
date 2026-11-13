# Micromouse

ERA213 Data Structure Assignment

- Member 1: Maze Representation
- Member 2: DFS + Stack
- Member 3: BFS + Queue

## Task 1 + Task 2 local integration

This branch integrates the Task 1 `Maze` and MMS motion layer with Task 2 DFS. The only production entry point is `Main.c`; it stops after DFS and does not include Member 3's BFS or complete delivery.

```sh
clang -std=c11 -O2 -I. -Itask1 API.c task1/maze.c task1/mms.c MazeDfs.c Main.c -o micromouse
./build-integration/test_maze_dfs
```

In CLion, open this repository and build the `micromouse` target. For all tests, configure CMake and run CTest:

```sh
cmake -S . -B build-integration
cmake --build build-integration
ctest --test-dir build-integration --output-on-failure
```

The original Task 2 DFS test implementation is retained under `tests/legacy/` only for regression testing. See [integration notes](docs/Task2.md) for source provenance, interfaces, simulator setup, and remaining work.
