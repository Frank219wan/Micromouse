# Full mission integration

## Source and scope

The release branch starts from Member 3's real Git commit `09749f91f11ea2b3e3b0891db5ee8e38fb44e107`, whose ancestry includes Member 1's `fe6f370bed9fe55e3a59ff53fb602c7f13e6cfad`. Its full-mission side is `e8a85b71a6585e8142aecdf7bffa0d87320dfd60`, which includes Member 2's original DFS commit `54da281`. The two histories are connected by a local merge once the reviewed tree is committed. All final Maze, MMS, BFS, and API source files use the original member paths; byte-identical copies from the former `task1/` directory and root API were removed from the release tree.

## State and flow

`MissionState` owns the only `Maze`. Its `cells[y][x]` records known `UNKNOWN`, `OPEN`, or `WALL` edges and physical visited cells. `Maze.mouse` and `Maze.heading` are the only robot pose. North increases `y`; east increases `x`. The DFS stores an active path stack, ordered package list/index, action counts, and a pointer to that same `Maze`. The BFS uses temporary queue, parent, and discovered arrays for planning; it does not reset the map or overwrite the map's visited flags.

The entry point initializes the map, checks simulator dimensions, senses the start, and runs DFS. A DFS sensor, turn, or move failure, or a forward move limit, ends the mission safely. On `MAZE_DFS_READY_FOR_BFS` or `MAZE_DFS_EXPLORED_ALL`, the orchestrator initializes `Task3Mission` with the DFS package list, `next_package`, and cumulative moves/turns. BFS follows known `OPEN` edges to each remaining package in order and then to `(15,15)`. The final state is complete only when the last package is collected and the mouse is physically at the drop cell.

Every physical turn and move goes through the Task 1 `mms_*` adapter. The adapter updates pose only after a successful simulator acknowledgement. DFS backtracking moves to the stack parent before popping; BFS senses after each forward move. Action counts increase only for successful acknowledgements. `MissionState` reports stage and total counts without double counting.

The package list is currently supplied as ordered command-line `(x,y)` pairs. A later package passed before its turn remains pending and BFS revisits it when due. There is no MMS pickup command in the supplied API, so collection is internal mission state. To adapt to the lecturer's round-specific array, pass those pairs in the Run Command in the required order, or replace only the argument loading in `Main.c` if the lecturer supplies a different configuration contract.

## Simulator setup

Use the release worktree as the algorithm directory. Build Command:

```sh
clang -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -I. -Itask1-maze/assignment-task1 -Itask1-maze/mms-c-master task1-maze/mms-c-master/API.c task1-maze/assignment-task1/maze.c task1-maze/assignment-task1/mms.c task1-maze/assignment-task1/task3_bfs.c MazeDfs.c Mission.c Main.c -o micromouse
```

Run Command without packages: `./micromouse`. For the deferred package test on `tests/mazes/dead-end.num`, use `./micromouse 1 0 0 1`. An optional overall forward move cap precedes the packages: `./micromouse --max-moves 200 1 0 0 1`. All diagnostics and the final summary go to stderr; stdout is reserved for the MMS protocol.

The files `tests/mazes/dead-end.num`, `long-dead-end.num`, `branching.num`, and `loop.num` provide reproducible 16×16 MMS mazes. `tests/mazes/generate.py` regenerates them. A blank maze can be selected from MMS's built-in list. Run each scenario after choosing the maze and appropriate algorithm, then check Run Output, the final mouse location, and the trace. MMS GUI tests are separate from CTest's protocol simulation.

## Verification and limits

The root `CMakeLists.txt` is the formal build: it links one entry point and one canonical copy of each source module. The original member demo and starter sources are preserved as historical examples and are not linked into `micromouse`. CTest covers Task 1 map/protocol, legacy DFS, shared-map DFS, independent BFS, complete mission scenarios A–H, and integrated protocol tests. The tests include shortest paths, cycles, unknown edges, boundary and capacity cases, package order, physical failure, and cumulative action counts. Run `cmake -S . -B build-full`, `cmake --build build-full`, and `ctest --test-dir build-full --output-on-failure` after any change.

The complete mission test has independent A, B, C, D, E, F, G, and H checks. A separate 2/4/6/8/10-package matrix uses one 16×16 virtual maze with alternating package destinations on a north spur and east corridor. Every later package is seen before it is due, then revisited in order by BFS. The test checks the shared `Maze`, physical trace, package progress at the DFS/BFS handoff, exact move counts, and turn counts reconstructed from the physical trace. A 10-second CTest timeout detects a stalled mission test. These matrix runs are automated virtual-simulator tests, not mms.app GUI runs.

| Packages | DFS moves/turns | BFS moves/turns | Total moves/turns |
| ---: | ---: | ---: | ---: |
| 2 | 70/7 | 32/5 | 102/12 |
| 4 | 70/7 | 40/11 | 110/18 |
| 6 | 70/7 | 52/17 | 122/24 |
| 8 | 70/7 | 68/23 | 138/30 |
| 10 | 70/7 | 88/29 | 158/36 |

The release worktree was built and run in real mms.app on two practice mazes. On `tests/mazes/branching.num` with six ordered virtual packages, the run reported `packages=6/6`, final `(15,15)`, DFS moves/turns `66/16`, BFS moves/turns `36/14`, total `102/30`. On the 15-cell north dead-end maze `tests/mazes/long-dead-end.num` with ten alternating package destinations, it reported `packages=10/10`, final `(15,15)`, DFS `90/7`, BFS `88/29`, total `178/36`. Both runs used this release worktree as the algorithm directory, and both matched the corresponding earlier full-mission baseline results. The simulator has no separate pickup API, so package-order checks rely on internal mission state and automated trajectory tests. These runs do not prove behavior in every unseen competition maze.

Before competition, confirm the lecturer's package configuration and pickup contract, the official action limit, and the actual scoring/termination rule. The current cap applies to acknowledged forward moves; turns are counted and reported but do not consume this cap. An unreachable package or drop cell ends with a failure status. No dynamic recovery after a simulator action or sensor failure is implemented.
