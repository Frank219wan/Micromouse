# Task 1 + Task 2 integration notes

This records the earlier `integration/maze-dfs` stage. The current three-module program, build command, tests, and simulator setup are documented in [FullMission.md](FullMission.md).

## Provenance and branch scope

Member 1's private `task1-maze-representation` branch was inspected through an authenticated Safari session because Git HTTPS fetch had no configured credentials. The branch page identified commit `fe6f370bed9fe55e3a59ff53fb602c7f13e6cfad`. A branch ZIP was downloaded and its Task 1 `maze.c/h`, `mms.c/h`, demo, and original tests copied without editing their contents into `task1/`. Its enhanced `API.c/h` replaced the root starter API in this integration branch. The Task 1 `main.c` was copied as `task1/tests/demo_main.c` for the original protocol test only. No files on Member 1's branch, `main`, or `feature/dfs` were changed.

The old Task 2 `Dfs.c/h` live under `tests/legacy/`, and all 15 original tests are still compiled. They are not part of the production program. The old separate `DfsMain.c` is absent on this branch. The only production entry point is the root `Main.c`.

## Shared state and algorithm

- `Maze.cells[y][x]` is the sole map. `Maze.mouse`, `Maze.heading`, and `Cell.visited` are the sole robot pose and visit state. North increases `y`; east increases `x`; directions are `NORTH=0,EAST=1,SOUTH=2,WEST=3`. Edges are `UNKNOWN/OPEN/WALL`.
- `MazeDfs` stores only a 256-cell active path stack, an ordered package array, `next_package`, a pointer to the shared `Maze`, and a status. It never writes `Maze.mouse`, `Maze.heading`, or `Cell.visited` directly.
- Each DFS step calls `mms_sense()`, then `maze_neighbors(..., true)` for known open, unvisited neighbors in north/east/south/west order. Before movement it calls `maze_can_move()`, uses `mms_turn_left/right()` to face the neighbor, calls `mms_sense()` again to confirm the new front, and calls `mms_forward()`. The Task 1 motion layer updates pose and visited only after the simulator acknowledges the action.
- On a dead end, the stack's parent is a physical destination. DFS turns, senses, and moves to the parent first; only then does it pop the child. Failed sensing, turning, or movement ends the run with `MAZE_DFS_ACTION_FAILED`. The stack and position are not advanced on a failed forward action.
- Package collection is virtual. When processing a physical cell, `next_package` advances only if its coordinate matches the next ordered package. A later package visited early is not collected. If DFS later returns to that cell, it can then collect it. Otherwise `MAZE_DFS_EXPLORED_ALL` hands the remaining package coordinates to BFS.
- `MAZE_DFS_READY_FOR_BFS` means all packages were collected and the drop cell `(15,15)` was physically visited. `MAZE_DFS_EXPLORED_ALL` means no unvisited reachable neighbor remains after backtracking to the root. These are exploration results, not mission completion; the mouse may still need BFS to revisit packages and reach the drop.

## Member 3 BFS handoff at the earlier stage

Read `dfs.maze` for `cells[y][x]`, `mouse`, `heading`, visited flags, and known open edges. Read `dfs.packages`, `dfs.package_count`, `dfs.next_package`, and `dfs.status` for mission progress. `maze_dfs_drop_discovered(&dfs)` queries the shared map; no second goal flag is maintained. BFS should call `maze_neighbors(..., false)` and maintain its own search visited/parent/distance arrays. It should route only through confirmed `OPEN` edges, visit remaining packages in order, and finally reach `(15,15)`. All physical moves should continue through Task 1's `mms_*` layer. The later implementation follows this contract; see [FullMission.md](FullMission.md).

## Build and test at the earlier stage

`CMakeLists.txt` builds the formal `micromouse` target from exactly one `Main.c` and one `API.c`. Test targets include Member 1's original map and protocol tests, the 15 old DFS regression checks, 11 new C11 integration checks using the real Task 1 maze and motion code with a virtual API, and three protocol scenarios against the formal executable. Compiler flags include C11 and `-Wall -Wextra -Wpedantic -Werror` on Clang/GNU. Run `ctest --test-dir build-integration --output-on-failure` after building.

In `mms.app`, add a separate algorithm whose directory is this repository. Build command: `clang -std=c11 -O2 -I. -Itask1 API.c task1/maze.c task1/mms.c MazeDfs.c Main.c -o micromouse`. Run command: `./micromouse 1 2 3 4` for packages `(1,2)` then `(3,4)`; replace these with the round's ordered coordinates. Use `./micromouse` only for an exploration-only check. The program prints diagnostics to stderr, leaving stdout for the simulator protocol.

## Decisions and limits at the earlier stage

- Member 3's BFS and final package delivery are not implemented. The formal program currently exits after DFS.
- Member 1's enhanced API reports protocol errors and requires a full `ack` for moves and turns. An `mms_*` failure stops this run; reset recovery is not implemented.
- The current virtual package array is supplied as ordered command-line pairs. Confirm with the lecturer whether competition setup will supply those arguments or require a source-level array for each round.
- The move limit is not yet enforced. Actual `mms.app` testing of this integrated executable is still required; earlier actual simulator evidence applies to the pre-integration Task 2 executable only.
- Because this is a private branch ZIP rather than an authenticated Git fetch, the local integration branch does not contain the Git object `fe6f370`. Recheck the source against the branch before any team review if Member 1 pushes another commit.
