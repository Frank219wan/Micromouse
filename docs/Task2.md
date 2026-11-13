# Task 2 DFS integration notes

## Scope and current state

`Main.c` preserves the left-wall starter. `DfsMain.c` is a separate executable for DFS exploration using the official C API. No Member 1 maze module or Member 3 BFS module was present when this branch was created. The 2D `DfsState.cells[x][y]` map in `Dfs.h` is an interim contract for Task 2 and must be reviewed with Member 1 before integration. `DfsMain.c` currently exits after DFS; it does not deliver packages or complete the mission.

The source template was copied from the locally downloaded `mms-c` tree. Its `Main.c` already renamed the conflicting `log()` function to `debugLog()`; that working change was retained. `API.c`, `API.h`, and the MIT `LICENSE` were copied unchanged.

## DFS behavior

- Coordinates: `(0,0)` at the southwest corner; `x` increases east, `y` increases north. Start heading north. Goal `(15,15)`.
- `DfsCell.edge[N,E,S,W]` is `DFS_UNKNOWN`, `DFS_OPEN`, or `DFS_WALL`. The map also stores `visited` per cell. Every observed edge is mirrored into its neighbor. Outer boundaries are walls.
- `DfsStack` stores the active physical DFS path as coordinates. Capacity is 256 cells. `push`, `pop`, `peek`, and `isEmpty` reject overflow and underflow.
- At each step, read front, left, and right sensors, update the map, and mark the current cell visited. Explore known open, unvisited neighbors in the fixed order north, east, south, west.
- A dead end moves the robot to the parent cell first, including any needed 90 or 180 degree turn and a fresh front-wall check. Only after `API_moveForward()` acknowledges success are coordinates changed and the stack popped. A failed move sets `DFS_MOVE_FAILED` and retains the old coordinates and stack.
- `dfs_init()` receives an ordered `DfsPoint` array. `next_package` advances only when the robot is physically on that package cell at the correct turn in the order. A later package visited early is not collected; a physical revisit can collect it. If DFS exhausts first, BFS must use the snapshot to revisit it.
- `DFS_READY_FOR_BFS` means all packages were collected and `(15,15)` was visited. `DFS_EXPLORED_ALL` means every reachable cell was visited. Neither status means the final delivery is complete.

## Interface questions for Member 1

1. Confirm origin, axis direction, and `cells[x][y]` indexing, or provide conversion functions.
2. Confirm direction numbering `N=0,E=1,S=2,W=3` and whether wall states are tri-state.
3. Confirm how the map records bidirectional edges and distinguishes visited from discovered but unvisited cells.
4. Agree on map ownership: either adapt `DfsState.cells` into Member 1's structure or replace this interim map with Member 1's API. Do not keep two authoritative maps.
5. Define reset handling and how to handle a sensor reading that contradicts a previously traveled open edge.

## Handoff for Member 3

After DFS stops, read `state.cells`, `state.position`, `state.direction`, `state.next_package`, `state.package_count`, `state.packages`, `state.drop_discovered`, and `state.status`. Use only `DFS_OPEN` edges; never route through `DFS_UNKNOWN`. `visited` identifies physically visited cells. If `next_package < package_count`, route to those package cells in order, physically collecting each on arrival. Then route to `(15,15)`. A package coordinate might have been visited earlier without being collected. No BFS code is included here.

## Test evidence

`tests/test_dfs.c` is a C11 unit test using an in-memory sensor/movement mock. It checks stack bounds, start, open region, corridor, dead end and physical backtracking, forks, loop, repeated visits, boundaries, package order, early package revisit, DFS termination, failed forward/backtrack moves, and a deferred package for BFS handoff. Run with `./test-dfs` or CTest. A separate local protocol smoke test exercised `API.c` against a two-cell simulator stub.

An actual `mms.app` run used its 16x16 blank maze and the separate `ERA213 DFS Test` configuration. The simulator built and ran the DFS program to completion. Its run output was `DFS status=1 position=(15,15) heading=E packages=0/0`, with visited cells visibly colored. This confirms only the exploration-only path in a blank maze. Ordered packages, dead ends, and forks have unit-test evidence but have not yet been run in the actual app.

## mms.app manual check

1. Open `mms.app`. Choose a 16x16 maze. Add an algorithm with the `+` button.
2. Directory: this repository directory. Build command: `clang -std=c11 -O2 API.c Dfs.c DfsMain.c -o micromouse-dfs`. Run command: `./micromouse-dfs 1 2 3 4` for packages `(1,2)` then `(3,4)`, or `./micromouse-dfs` for an exploration-only check. Replace sample coordinates with the round's actual ordered list.
3. Run and inspect green visited cells and discovered walls. Try a dead end, a fork, and an early later-package visit. Review simulator stderr for the final DFS status, position, heading, and package count. Do not read the exit status as proof of delivery.
4. Verify that the mouse makes no wall crossings, physically returns from a dead end, and stops at the prescribed DFS condition. Then connect Member 3's BFS for remaining package revisits and drop-off.

`API.c` uses stdout exclusively for simulator commands; DFS diagnostics use stderr. The official mms API has no package-pick command, so collection here is virtual state only. The current program does not handle the simulator's reset button or a move budget; both need integration decisions before a tournament run.

## Branch plan

Local `setup/starter` contains the clean baseline commit. `feature/dfs` branches from it. The shared `main` has not been changed or merged. Once the team reviews the baseline, it can be integrated into `main` through the team's approved workflow, then the DFS branch can be reviewed separately. No remote branches or other members' files were created or changed by Task 2.
