# Candidate Main_v2.c (not submitted)

`submission/Main.c` is unchanged. This candidate must not replace it after the
submission deadline (4 December 2026) unless the lecturer agrees.

## What changed

Only Task 2 (DFS) changed. Task 1, BFS, package order and the stop conditions
A and B are the same, and BFS still starts only once, after the DFS ends.

1. Branch order uses an estimated distance through unvisited cells (known walls
   respected, unknown edges treated as open) instead of plain Manhattan distance.
2. `DFS_DEFER_BRANCHES`: a branch that provably cannot reach the next target is
   postponed. It is still explored before Condition B is declared.
3. `DFS_RETURN_TO_PACKAGE`: if the next package was passed too early, the mouse
   walks back along the DFS tree and collects it during the DFS phase.

There are no maze-specific values. The code was compared on the general maze
sets below; no constant was tuned on the competition maze.

## Results (mean moves / turns, every run completed)

| Test set | Current Main.c | Main_v2.c | Only 2 off | Only 3 off |
|---|---|---|---|---|
| 940 reference runs | 449.2 / 293.1 | 236.3 / 145.6 | 368.6 / 237.6 | 407.0 / 264.3 |
| 2430 runs on 486 classic mazes | 518.5 / 282.9 | 342.4 / 171.9 | 453.2 / 241.4 | 513.8 / 277.6 |
| robotic-2009-final, 500 random package sets | 485.3 / 280.0 | 286.8 / 149.3 | 410.9 / 230.9 | 476.7 / 272.9 |
| robotic-2009-final, 4 template packages | 170 / 96 | 140 / 80 | 170 / 96 | 140 / 80 |

Against the current Main.c, v2 needs more moves in 3 of 940, 57 of 2430 and
1 of 500 runs. All 940 reference runs and the 11 edge cases also pass the
protocol simulator, which checks walls, package order and Conditions A and B.
These are virtual runs; v2 has not been run in the real mms window.

## Questions for the lecturer

- May the DFS postpone a branch that cannot lead to the next package?
- May the mouse walk back along the DFS tree to a package it passed too early,
  before the BFS phase starts?

If either answer is no, set that switch to 0.
