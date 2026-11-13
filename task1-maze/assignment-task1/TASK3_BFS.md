# Task 3 — BFS and Queue

This module plans routes over the part of the maze already known to be open. `UNKNOWN` edges are excluded, so a route is never planned through an unexplored passage. BFS keeps its own search state and does not change `Cell.visited`.

## Interface

- `task3_find_path` returns the shortest known route as cells to enter. The starting cell is omitted and the target is included.
- `task3_go_to` follows that route using `mms_turn_left`, `mms_turn_right`, and `mms_forward`. It senses after every successful forward move.
- `task3_complete_delivery` visits packages in order, then travels to the drop-off. Only the next package in the list can be collected; crossing a later package early does not collect it, so the robot revisits it after earlier packages are collected.

## Integration after DFS

Initialize the map, check the simulator dimensions, and sense the starting cell before exploration. After Member 2 finishes DFS, initialize `Task3Mission` from the shared state: carry forward `collected`, `moves`, and `turns` instead of resetting them. Set `next_package` to the current `collected` count, `max_moves` to `MAX_MOVES`, and the mission counters to the current move and turn totals.

Call `task3_complete_delivery(&maze, &mission)` after DFS. Copy `mission.next_package`, `mission.moves`, and `mission.turns` back to the shared state even if the call fails, so the final report includes actions that already succeeded. A failed call means a target has no known route, a movement action failed, or the forward-move limit was reached.

`maze` is the shared `Maze` from Member 1. Motion goes through `mms_*`, so position and heading are updated only after simulator acknowledgement. A successful `task3_go_to` only promises arrival at its target; when that target is a package, also check that `mission.next_package` advanced.

The planner finds the shortest route in the currently discovered map. That route may be longer than the globally shortest route because unknown passages remain blocked until they are explored.
