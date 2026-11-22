# Competition-oriented DFS/BFS experiment

Branch `experiment/dynamic-dfs-bfs`, worktree `Micromouse-dynamic-experiment`, based on GitHub `main` `ce2a07c6b71e0d9080f36849879eeddef56d2a48` (verified read-only with `git ls-remote`). No commit or remote write was made. The top-level CMake targets use the canonical top-level sources; the duplicate `Micromouse-integration-team-release/` tree inherited from `main` was not changed or linked.

## Rules and integration boundary

The local assignment PDF, page 5, says DFS continues until every package is collected and drop-off discovered, **or** all reachable cells are explored, then BFS is used as needed. The lecturer has orally permitted changing algorithm order, but has not explicitly waived this written DFS stop condition. The dynamic early switch therefore remains an **experiment**, not a competition-ready replacement. Page 6 ranks: completion; if both complete, fewer total moves then fewer turns; if neither completes, more ordered packages, then shorter Manhattan distance to drop-off, then more moves (deliberate loops excluded).

The starter `API.h` has no package-coordinate or pickup API. `Main.c` currently accepts ordered `(x,y)` pairs from its Run Command and tracks virtual pickup internally. Before competition, confirm whether the lecturer edits a C array, an MMS Algorithm Run Command, or supplies another adapter. The `--max-moves` cap counts acknowledged `API_moveForward` actions across DFS and BFS; comparison with MMS Stats has **not** been verified in this experiment.

## Implementation

Three independent CMake targets use the same Maze, MMS and BFS modules: `micromouse` (Original NESW DFS then BFS), `micromouse_guided` (Manhattan-guided DFS then BFS), and `micromouse_dynamic` (guided DFS with dynamic BFS navigation). The latter uses known reciprocal OPEN edges only. When the due package or drop is reachable on the discovered map, the existing Task 3 BFS/Queue navigates to it. Otherwise, Task 2 DFS/explicit Stack explores one physical step. After every DFS arrival, the mouse senses that cell before switching to BFS. This fixes an initially observed bug where a package reached by DFS was collected by zero-length BFS before its side walls were sensed; five development missions initially failed with undiscovered reachable cells. All five pass after the fix.

Every BFS movement leaves the old DFS path obsolete. The dynamic scheduler resets only the active Stack to the **acknowledged** current position, preserving the shared `Maze`, `visited`, package progress and cumulative actions. If a DFS episode exhausts its local path, BFS finds the nearest reachable visited frontier with a known OPEN unvisited neighbor; DFS restarts there. If no frontier exists and the target remains unreachable, it stops safely. Sensor/action failures and cap exhaustion stop without inventing a position change. DFS and BFS segment counters sum to the mission totals.

This is still a real DFS/Stack traversal during exploration and the original BFS/Queue implementation during routing. It does not use the simulator's hidden maze. BFS minimizes known-route moves; equal-length routes currently follow NESW discovery order and are **not** optimized for fewest turns. Turn-aware tie-breaking and BFS travel toward a frontier before local DFS exhaustion are research ideas, not implemented results.

## Paired virtual-MMS experiment

Historical structured/2027 cases: 55 package configurations on nine layouts. Development: 25 new random layouts (`31001`–`31025`) × three package orderings × five counts = 375 configurations. Holdout: 25 other layouts (`71001`–`71025`) × three orders × 2/4/6/8/10 packages = 375 configurations. Each strategy used the same maze, package order and cap; `unlimited`, 150, 200, 250, 300, 400 and 600 are experimental forward-move caps. These 805 configurations represent 59 layouts; configurations on one layout are correlated. The random generator and seeds are reproducible. Detailed rows include completion, collected packages, DFS/BFS moves and turns, final pose, stop status and phase route counters under `build-dynamic/study/`.

### Holdout, unlimited moves (375 configurations)

| Strategy | Completed | Average moves | P95 moves | Worst paired regression | Wins / ties / losses vs Original |
| --- | ---: | ---: | ---: | --- | ---: |
| Original | 375 | 555.26 | 726.0 | 0 | 0 / 375 / 0 |
| Guided | 375 | 506.22 | 726.6 | +398, `random-71008`, 2 packages | 231 / 24 / 120 |
| Dynamic | 375 | 371.91 | 605.2 | +302, `random-71008`, 2 packages | 343 / 8 / 24 |

Dynamic total holdout moves: 139,468 vs Original 208,222 (68,754 fewer); total turns: 94,597 vs 142,216. It still has 24 losing paired cases and a severe +302 case. In `random-71008` two-package mission, Original/Guided/Dynamic need 150/548/452 moves, respectively. The improvement is not uniform.

### Holdout cap completion (out of 375)

| Experimental cap | Original | Guided | Dynamic | Dynamic-only completions | Original-only completions |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 150 | 15 | 43 | 57 | 45 | 3 |
| 200 | 23 | 55 | 80 | 60 | 3 |
| 250 | 35 | 62 | 101 | 72 | 6 |
| 300 | 41 | 70 | 125 | 89 | 5 |
| 400 | 57 | 85 | 183 | 134 | 8 |
| 600 | 201 | 232 | 351 | 151 | 1 |

The paired win/loss script applies the PDF page-6 order, including distance to drop-off and the unusual higher-moves final tie-break when neither finishes. The per-case CSV records all failures and package progress. Dynamic achieves higher aggregate completion at each tested cap but can still lose a particular round.

## Verification and remaining work

Apple Clang strict C11 (`-Wall -Wextra -Wpedantic -Werror`) build passed. CTest **13/13 passed**: Task 1 map/protocol, DFS/Stack and backtracking, BFS/Queue, original full mission/protocol, three strategy choice checks, dynamic multi-switch/position/counter check, unreachable target, failed sensor, failed move, move cap, and the new global reachability audit. The paired evaluator ran all three strategies over all seven caps and validated action sums, cap bounds, ordered package counts and final `(15,15)` on complete rows. These are virtual MMS tests, **not** real GUI measurements.

### Final stack and reachability audit (2026-11-20)

The active DFS Stack is local to one episode. Its old path is intentionally discarded **only after BFS physically moves**; a zero-length BFS pickup leaves it intact. `MAZE_DFS_LOCAL_EXHAUSTED` now distinguishes a local Stack root with no new neighbor from `MAZE_DFS_EXPLORED_ALL`. The latter is set by the scheduler only when no known reachable frontier remains. A minimal branching maze forces BFS to cross several visited cells to reach another unvisited branch after a Stack reset; its two ordered packages and final drop-off complete. A test-only checkpoint checks Stack top against actual virtual mouse pose, Stack edge adjacency/OPEN state, visited, and heading at each DFS/BFS transition. It never supplies information to the algorithm.

For 50 seeded hidden random mazes, the test fixture isolated the drop-off and independently computed the true reachable set from `(0,0)`. Each run continued until `MAZE_DFS_EXPLORED_ALL`; **12,707 reachable cells in aggregate were visited, with zero missing or extra cells**. Known map edges were compared against true walls only in the test oracle. The algorithm itself reads only sensor observations and the shared discovered Maze. This establishes completeness for these mazes and the minimal branch fixture, not a formal proof for every possible maze.

Added one CTest (`dynamic_reachability`) plus new assertions inside `dynamic_failures`: zero-length BFS pickup immediately followed by the next package, and caps exhausted before and after a BFS switch. The multi-switch test also verifies a physical DFS backtrack followed later by BFS, using a test-only per-move phase trace. A cap exhausted just after BFS previously produced `MISSION_BFS_FAILED` if the next target was unknown; it now reports `MISSION_MOVE_LIMIT` while retaining acknowledged position and counters. The refactor did not change mission trajectories: development still completes 375/375 at average **375.00 moves**, holdout 375/375 at **371.91 moves**, with the same +310/+302 worst paired regressions. Full before/after CSV and JSON remain under `build-dynamic/study/` and `build-dynamic/audit-study/`.

This audit does not remove the page-5 rule conflict: Dynamic still switches to BFS before the written DFS stop condition. Formal adoption remains pending the lecturer's explicit approval.

### Direct MMS A/B commands

Set Algorithm Directory to `/Users/wansiyu/Desktop/Data Structure/Assignment/Micromouse-dynamic-experiment`. In MMS, use one Build Command per algorithm profile:

```sh
/Applications/CLion.app/Contents/bin/cmake/mac/aarch64/bin/cmake --build build-dynamic --target micromouse
/Applications/CLion.app/Contents/bin/cmake/mac/aarch64/bin/cmake --build build-dynamic --target micromouse_dynamic
```

The first command belongs to the Original profile, the second to Dynamic. After selecting each maze file, reset MMS and use the matching Run Command prefix shown below with the same arguments for both algorithms:

| Maze file (absolute path under this worktree) | Run Command arguments | Virtual Original / Dynamic moves; GUI result |
| --- | --- | --- |
| `build-dynamic/gui-mazes/blank.num` | `--max-moves 4096 15 15 15 8 14 6 9 9 8 8 9 5 8 4 3 7` | 550 / 84; **NOT RUN** |
| `build-dynamic/gui-mazes/random-71008.num` | `--max-moves 4096 15 0 13 13` | 150 / 452; **NOT RUN** |
| `build-dynamic/gui-mazes/random-2027-near.num` | `--max-moves 4096 1 0 4 9 3 12 10 4` | 326 / 226; **NOT RUN** |

Original Run Command prefix: `./build-dynamic/micromouse`. Dynamic Run Command prefix: `./build-dynamic/micromouse_dynamic`. Both use the same ordered package coordinates. The third maze has eight BFS routes and seven DFS restarts in the virtual test. Compare actual pose, packages, DFS/BFS counters, and MMS Stats after each GUI run; do not copy the virtual numbers into the GUI results.

Absolute maze files:

```text
/Users/wansiyu/Desktop/Data Structure/Assignment/Micromouse-dynamic-experiment/build-dynamic/gui-mazes/blank.num
/Users/wansiyu/Desktop/Data Structure/Assignment/Micromouse-dynamic-experiment/build-dynamic/gui-mazes/random-71008.num
/Users/wansiyu/Desktop/Data Structure/Assignment/Micromouse-dynamic-experiment/build-dynamic/gui-mazes/random-2027-near.num
```

Complete Run Commands (use the Original or Dynamic profile with its corresponding executable):

```sh
./build-dynamic/micromouse --max-moves 4096 15 15 15 8 14 6 9 9 8 8 9 5 8 4 3 7
./build-dynamic/micromouse_dynamic --max-moves 4096 15 15 15 8 14 6 9 9 8 8 9 5 8 4 3 7
./build-dynamic/micromouse --max-moves 4096 15 0 13 13
./build-dynamic/micromouse_dynamic --max-moves 4096 15 0 13 13
./build-dynamic/micromouse --max-moves 4096 1 0 4 9 3 12 10 4
./build-dynamic/micromouse_dynamic --max-moves 4096 1 0 4 9 3 12 10 4
```

Real mms.app GUI A/B/C comparison: **NOT RUN**. The app opened, but its configuration control brought up a file dialog and no identical-condition three-build mission was completed. Generated `.num` mazes are in `build-dynamic/gui-mazes/`. For manual reproduction, set Algorithm Directory to this worktree; configure CMake once with `cmake -S . -B build-dynamic -DCMAKE_C_COMPILER=clang`, then set Build Command to `cmake --build build-dynamic --target micromouse micromouse_guided micromouse_dynamic`. Run Commands for the same four-package `random-2027-near.num` maze are:

```sh
./build-dynamic/micromouse --max-moves 4096 1 0 4 9 3 12 10 4
./build-dynamic/micromouse_guided --max-moves 4096 1 0 4 9 3 12 10 4
./build-dynamic/micromouse_dynamic --max-moves 4096 1 0 4 9 3 12 10 4
```

Reset the maze before each run. Repeat on `complex-branches.num` with eight packages `15 15 15 8 14 6 15 2 15 0 12 1 10 1 4 5`, and on `long-dead-end.num` with coordinates from `experiment_original --case long-dead-end 10 4096 tests/mazes`. Compare actual MMS Stats, stderr mission counters, mouse path, package order and final pose. Virtual results must not be labeled GUI results.

**Recommendation:** keep the current formal program unchanged. Dynamic scheduling shows a large holdout gain but violates the literal page-5 DFS stop sequence unless the lecturer expressly permits early route switching. It also retains significant single-round regressions and lacks real MMS GUI validation. Confirm the stopping rule, package input contract and move-count semantics before considering adoption.
