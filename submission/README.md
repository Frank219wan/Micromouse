# Final submission: `Main.c` (strict two-phase)

`submission/Main.c` is the single file to hand in. It is built from the
official `Main_PickDrop_Template_Student.c` and needs only the simulator's
`API.h` / `API.c`.

- **Phase 1, DFS**: explicit Stack, Visited marks and stack backtracking.
  Packages are collected in `PACKAGES[]` order on every cell reached (also
  while backtracking). DFS stops only on **Condition A** (all packages
  collected and (15,15) visited) or **Condition B** (all reachable cells
  explored: no stack cell has an unvisited OPEN neighbour).
- **Move-saving DFS options (on)**: `DFS_LAZY_END` (stop with Condition B as
  soon as every reachable cell is explored, no walk back to (0,0)),
  `DFS_STACK_SHORTCUT` (backtrack straight to a lower stack cell when it is an
  open neighbour) and `DFS_TARGET_GUIDED` (try the neighbour closest to the
  next package first). Mean moves on the 940 test cases 545.9 -> 449.2; see
  `candidates/README.md`. All three at `0` gives the earlier frozen version.
- **Phase 2, BFS**: Queue over known OPEN edges only, fewest moves first and
  fewest turns as tie-break. Visits the remaining packages in order, then the
  drop-off. No switch back to DFS, no frontier search; no known route means
  the mission fails and the template's results line is printed.
- Packages come only from the `PACKAGES[]` line (the lecturer edits it).
- Only `API_moveForward()` and the `API_wall*()` / `API_maze*()` return values
  are used, so it compiles with the original mms-c `API.h` (where
  `turnLeft`, `setColor`, ... are `void`) and with the team's modified one.
- stdout is left to the simulator; all logs go to stderr.
- `MAX_MOVES` is only a safety guard (100000) because the tournament has no
  move limit. `DFS_TARGET_GUIDED` is `1` (the lecturer only forbids dynamic DFS/BFS
  switching).

## mms setup

Put `Main.c`, `API.c`, `API.h` in one folder. Build command, for example:
`gcc Main.c API.c -o main` (Windows: `-o main.exe`), run command `./main`.

## Tests

```
# strict reference build of the existing modules (clang; gcc trips -Werror in the test driver)
CC=clang cmake -S . -B build && cmake --build build
python3 submission/tests/run_submission_tests.py \
    --api task1-maze/mms-c-master/original \
    --reference build/experiment_original --seeds 60
```

The runner rewrites the `PACKAGES[]` line per case, compiles `Main.c` with the
original mms-c `API.c`, and drives it through the real text protocol with
`mms_protocol_sim.py`. It checks wall crashes, package order, that Condition
A/B really hold when DFS stops, that every move uses a sensed edge, and that
the results line matches the simulator. For the reference suite every case must
complete; with `--match-reference --set DFS_LAZY_END=0 --set
DFS_STACK_SHORTCUT=0 --set DFS_TARGET_GUIDED=0` moves and turns must equal the
old strict build (`Mission.c` without `MISSION_DYNAMIC`).
