# Task 3 — BFS and Queue

This module plans routes over the part of the maze already known to be open.
`UNKNOWN` edges are excluded, so a route is never planned through an unexplored
passage. BFS keeps its own search state and does not change `Cell.visited`.

## Interface

- `task3_find_path` returns the shortest known route as cells to enter. The
  starting cell is omitted and the target is included.
- `task3_go_to` follows that route using `mms_turn_left`, `mms_turn_right`, and
  `mms_forward`. It senses after every successful forward move.
- `task3_complete_delivery` visits packages in order, then travels to the
  drop-off. Only the next package in the list can be collected; an earlier
  crossing of a later package does not count, so the robot will revisit it
  when it becomes the next target.

Initialize the shared mission state once, after `maze_init`, a successful
`mms_check_dimensions`, and the first successful `mms_sense`:

```c
static const Position packages[] = {{3, 4}, {10, 2}, {7, 12}, {13, 9}};
Task3Mission mission = {
    .packages = packages,
    .package_count = sizeof(packages) / sizeof(packages[0]),
    .next_package = 0,
    .drop_off = {15, 15},
    .max_moves = 3000,
    .moves = 0,
    .turns = 0
};
```

After Member 2's DFS has finished exploring, call:

```c
if (!task3_complete_delivery(&maze, &mission)) {
    /* Report an unreachable target, movement error, or exhausted move limit. */
}
```

The counters stay in `mission` across calls, so the caller can report
`mission.next_package`, `mission.moves`, and `mission.turns` at the end. A
successful `task3_go_to` only means the requested cell was reached; callers
that target a package should also check that `next_package` advanced.

The planner finds the shortest route in the currently discovered map. That
route may be longer than the globally shortest route because unknown passages
remain blocked until they are explored.
