# Full mission integration

## Source and scope

Local branch: `integration/full-mission`, created from the Task 1/2 integration commit `96a1ff2`. Member 3's private `task3-bfs` branch was inspected through authenticated GitHub; its page identified commit `09749f91f11ea2b3e3b0891db5ee8e38fb44e107`. A branch ZIP supplied the unchanged `task3_bfs.c`, `task3_bfs.h`, and `TASK3_BFS.md`. `git fetch` was attempted but failed because local Git HTTPS credentials were unavailable. This branch therefore does not contain Member 3's Git commit object. The branch ZIP's Task 1 `maze.c/h`, `mms.c/h`, and `API.c/h` matched the local versions, so no Task 1 files were replaced. No remote write, merge, or rebase was performed.

## State and flow

`MissionState` owns the only `Maze`. Its `cells[y][x]` records known `UNKNOWN`, `OPEN`, or `WALL` edges and physical visited cells. `Maze.mouse` and `Maze.heading` are the only robot pose. North increases `y`; east increases `x`. The DFS stores an active path stack, ordered package list/index, action counts, and a pointer to that same `Maze`. The BFS uses temporary queue, parent, and discovered arrays for planning; it does not reset the map or overwrite the map's visited flags.

The entry point initializes the map, checks simulator dimensions, senses the start, and runs DFS. A DFS sensor, turn, or move failure, or a forward move limit, ends the mission safely. On `MAZE_DFS_READY_FOR_BFS` or `MAZE_DFS_EXPLORED_ALL`, the orchestrator initializes `Task3Mission` with the DFS package list, `next_package`, and cumulative moves/turns. BFS follows known `OPEN` edges to each remaining package in order and then to `(15,15)`. The final state is complete only when the last package is collected and the mouse is physically at the drop cell.

Every physical turn and move goes through the Task 1 `mms_*` adapter. The adapter updates pose only after a successful simulator acknowledgement. DFS backtracking moves to the stack parent before popping; BFS senses after each forward move. Action counts increase only for successful acknowledgements. `MissionState` reports stage and total counts without double counting.

The package list is currently supplied as ordered command-line `(x,y)` pairs. A later package passed before its turn remains pending and BFS revisits it when due. There is no MMS pickup command in the supplied API, so collection is internal mission state. To adapt to the lecturer's round-specific array, pass those pairs in the Run Command in the required order, or replace only the argument loading in `Main.c` if the lecturer supplies a different configuration contract.

## Simulator setup

Use this repository as the algorithm directory. Build Command:

```sh
clang -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 -I. -Itask1 API.c task1/maze.c task1/mms.c task1/task3_bfs.c MazeDfs.c Mission.c Main.c -o micromouse
```

Run Command without packages: `./micromouse`. For the deferred package test on `tests/mazes/dead-end.num`, use `./micromouse 1 0 0 1`. An optional overall forward move cap precedes the packages: `./micromouse --max-moves 200 1 0 0 1`. All diagnostics and the final summary go to stderr; stdout is reserved for the MMS protocol.

The files `tests/mazes/dead-end.num`, `branching.num`, and `loop.num` provide reproducible 16×16 MMS mazes. `tests/mazes/generate.py` regenerates them. A blank maze can be selected from MMS's built-in list. Run each scenario after choosing the maze and appropriate algorithm, then check Run Output, the final mouse location, and the trace. MMS GUI tests are separate from CTest's protocol simulation.

## Verification and limits

CTest covers Task 1 map/protocol, legacy DFS, shared-map DFS, independent BFS, complete mission scenarios A–H, and integrated protocol tests. The tests include shortest paths, cycles, unknown edges, boundary and capacity cases, package order, physical failure, and cumulative action counts. Run `cmake -S . -B build-full`, `cmake --build build-full`, and `ctest --test-dir build-full --output-on-failure` after any change.

The complete mission test has independent A, B, C, D, E, F, G, and H checks. A separate 2/4/6/8/10-package matrix uses one 16×16 virtual maze with alternating package destinations on a north spur and east corridor. Every later package is seen before it is due, then revisited in order by BFS. The test checks the shared `Maze`, physical trace, package progress at the DFS/BFS handoff, exact move counts, and turn counts reconstructed from the physical trace. A 10-second CTest timeout detects a stalled mission test. These matrix runs are automated virtual-simulator tests, not mms.app GUI runs.

| Packages | DFS moves/turns | BFS moves/turns | Total moves/turns |
| ---: | ---: | ---: | ---: |
| 2 | 70/7 | 32/5 | 102/12 |
| 4 | 70/7 | 40/11 | 110/18 |
| 6 | 70/7 | 52/17 | 122/24 |
| 8 | 70/7 | 68/23 | 138/30 |
| 10 | 70/7 | 88/29 | 158/36 |

Real mms.app was exercised on Blank, Dead End, Branching, Loop, and the two-package Dead End mission. The observed two-package run completed at `(15,15)` with `packages=2/2`, DFS moves/turns `62/7`, BFS moves/turns `32/5`, total `94/12`. The single run is evidence for those configurations, not every competition maze.

Before competition, confirm the lecturer's package configuration and pickup contract, the official action limit, and the actual scoring/termination rule. The current cap applies to acknowledged forward moves; turns are counted and reported but do not consume this cap. An unreachable package or drop cell ends with a failure status. No dynamic recovery after a simulator action or sensor failure is implemented.
