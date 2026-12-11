# Move-saving options

**Adopted 2026-12-11:** `submission/Main.c` now has all three switches on
(1/1/1). Results of that run: `submission/results/options_940.csv`.

`Main_options.c` is the same program with the switches at their first
candidate setting (1/0/0), kept for comparison. The report's numbers were
written for the frozen 0/0/0 version and must be updated.

All options keep the strict rules: one DFS phase (explicit Stack, Visited,
backtracking) that stops only on Condition A or B, then BFS only, never back
to DFS; packages collected strictly in `PACKAGES[]` order.

| Switch | What it does | Rule risk |
|---|---|---|
| `DFS_LAZY_END` | Stops DFS with Condition B the moment no stack cell has an unvisited OPEN neighbour (= all reachable cells explored), instead of first walking the rest of the stack back to (0,0). | Very low. The walk-back explores nothing; the protocol simulator confirms Condition B truly holds at every stop. |
| `DFS_STACK_SHORTCUT` | While backtracking, if a fully explored cell lower in the stack is an OPEN neighbour, step straight to it and pop the cells in between. Uses only the stack, no BFS. | Low to medium. Still stack backtracking, but the path is not the exact reverse of the forward path; confirm with the lecturer if backtracking must retrace every cell. |
| `DFS_TARGET_GUIDED` | Unvisited neighbours tried closest-first (Manhattan) to the next package / drop-off; ties to fewer turns. | Medium when measured. Frank reported on 2026-12-11 that the lecturer only forbids dynamic DFS/BFS switching; written confirmation is still advisable. |

## Results

Reference suite = the 940 configurations of `run_submission_tests.py`.
Classic suite = 486 real competition mazes from
github.com/micromouseonline/mazefiles (`classic/`), 2, 4, 6, 8 and 10 random
reachable packages each (2430 cases, seed 2026, `bench/classic.py`).
"Worse" = cases with more moves than the current submission.

| Option (switches L/S/G) | Ref. mean moves | Classic mean moves | Turns (ref / classic) | Blank maze, template packages | Worse cases (ref / classic) |
|---|---|---|---|---|---|
| Current submission (0/0/0) | 545.9 | 595.4 | 366.5 / 326.7 | 546 moves, 68 turns | – |
| Lazy end (1/0/0) | 527.5 (−3.4%) | 571.9 (−3.9%) | 355.7 / 318.0 | 296, 36 | 0 / 0 |
| Lazy + stack shortcut (1/1/0) | 502.8 (−7.9%) | 550.3 (−7.6%) | 333.9 / 302.9 | 296, 36 | 17 / 19 |
| Lazy + guided (1/0/1) | 473.1 (−13.3%) | 540.5 (−9.2%) | 312.4 / 297.0 | 110, 34 | 109 / 317 |
| Lazy + shortcut + guided (1/1/1) | 449.2 (−17.7%) | 518.5 (−12.9%) | 293.1 / 282.9 | 108, 30 | 89 / 237 |

All four candidate settings pass the protocol test runner (940/940 complete,
no wall crash, package order, Condition A/B checked at the DFS stop):

```
python3 submission/tests/run_submission_tests.py \
    --api task1-maze/mms-c-master/original --reference build/experiment_original --seeds 60 \
    --main submission/candidates/Main_options.c \
    --set DFS_LAZY_END=1 --set DFS_STACK_SHORTCUT=1 --set DFS_TARGET_GUIDED=0
```

Measured but not offered (higher rule risk): flood-fill guided ordering
(about 2% better than Manhattan) and BFS-planned backtracking routes during
DFS (about −21% / −15% with guidance), which uses BFS inside the DFS phase and
looks like the forbidden DFS/BFS switching.

## Fast benchmark (`bench/`)

`bench/build.sh VARIANT.c OUT` links a Main.c variant with `harness.c` (a fake
in-process mms API, one fork per case); 940 cases run in under a second.
`bench/dump.py EXPERIMENT_ORIGINAL tests/mazes` writes `cases.txt`;
`bench/classic.py mazefiles/classic` writes `classic_cases.txt`;
`bench/stats.py OUT_FILE...` prints the means.
