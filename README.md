# Micromouse

ERA213 Data Structure Assignment

Member 1: Maze Representation
Member 2: DFS + Stack
Member 3: BFS + Queue

## Local builds

The original left-wall starter remains in `Main.c`:

```sh
clang -std=c11 -O2 API.c Main.c -o micromouse
```

Task 2 DFS has a separate simulator entry point, so the starter remains usable:

```sh
clang -std=c11 -O2 API.c Dfs.c DfsMain.c -o micromouse-dfs
clang -std=c11 -Wall -Wextra -Wpedantic -O2 Dfs.c tests/test_dfs.c -I. -o test-dfs
./test-dfs
```

Open this directory in CLion to use `CMakeLists.txt`. Choose the `micromouse-dfs` target for the DFS program or `test-dfs` for unit tests. See [Task 2 integration notes](docs/Task2.md) before connecting the other members' modules.
