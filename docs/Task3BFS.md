# Task 3: BFS and Queue

## What the planner guarantees

`task3_find_path_oriented` plans on the shared `Maze` without changing it. It
uses only edges marked `OPEN`; both `WALL` and `UNKNOWN` edges are excluded.
The first search is ordinary BFS, so the chosen route has the fewest moves in
the currently known map. A second pass considers only edges that advance one
BFS distance layer and minimizes turns among those shortest routes. It never
adds a move to reduce turns.

Turn cost matches the motion adapter: continuing straight costs zero 90-degree
turns, a left or right change costs one, and turning around costs two. The
initial heading is part of the planner input, so the same maze can choose a
different equal-length route when the robot starts facing another direction.
If two routes have the same move and turn counts, the existing N, E, S, W
neighbor order provides a stable tie-break.

The search queue, distance table, turn costs, and parent headings are local
temporary data. They do not use or overwrite `Cell.visited`, which records
where the physical mouse has actually been. The returned path excludes its
start cell and includes its target. The 16 by 16 grid needs at most 255 moves;
a 256-position buffer is sufficient. Planning from a cell to itself returns
a valid zero-length path.

## API and result meanings

| API | Purpose |
| --- | --- |
| `task3_find_path_oriented(...)` | Pure path planning with an explicit starting heading. |
| `task3_find_path(...)` | Compatibility wrapper; takes the heading from `maze->heading`. |
| `task3_go_to_status(...)` | Plans from the current mouse pose, physically follows the route, and returns a detailed status. |
| `task3_go_to(...)` | Compatibility wrapper that returns only success or failure. |
| `task3_complete_delivery_status(...)` | Collects remaining packages in order, then travels to the drop-off, with detailed failure status. |
| `task3_complete_delivery(...)` | Compatibility wrapper that returns only success or failure. |

`Task3PathStatus` distinguishes a found route, no route in the currently known
OPEN-edge graph, invalid input, and an undersized output buffer. For physical
execution, `Task3Status` distinguishes:

- `TASK3_REACHED`: the mouse reached the requested goal.
- `TASK3_NO_KNOWN_ROUTE`: no known OPEN-edge route exists. The planner took no
  movement action. A mission scheduler may resume exploration, update the map,
  and call the planner again.
- `TASK3_MOVE_LIMIT_REACHED`: the shared forward-move budget prevents the next
  step.
- `TASK3_ACTION_FAILED`: a turn, forward action, or sensor operation failed.
  Some earlier steps in this call may already have succeeded; use the shared
  `Maze` pose and mission counters before deciding what to do next.
- `TASK3_INVALID_STATE`: the mission or route data is inconsistent.

The old boolean functions remain available for existing callers, but callers
that need to distinguish “no known route yet” from an action failure should
use the status-returning functions.

## Replanning and scheduler handoff

Each `task3_go_to_status` call builds a fresh plan from `maze->mouse` and
`maze->heading`; it does not cache a stale queue or reset package progress.
Repeated calls can target the next package, a package that was passed earlier,
the drop-off `(15,15)`, or another agreed exploration goal. A no-route result
is deliberately not treated as mission completion. The caller decides whether
to continue DFS and when it is safe to call BFS again.

The BFS module does not modify `Mission.c` or the DFS stack. The scheduler must
pass the one shared `Maze`, preserve `Task3Mission.next_package` and cumulative
action counters, and ensure the DFS stack's top still agrees with the physical
mouse before resuming DFS. The current fixed DFS-to-BFS mission flow can keep
using the boolean wrappers; dynamic DFS/BFS switching requires a coordinated
Member 2 integration change.

## Queue and parent-path outline

1. Enqueue the start cell, mark it in BFS's private distance table, and set
   its distance to zero.
2. Dequeue cells FIFO. Enqueue each unseen neighbor connected by a known OPEN
   edge and assign its parent distance. FIFO processes distance `d` before
   `d+1`, which is why the first discovered distance is the minimum move count.
3. In queue order, propagate turn costs only along edges from distance `d` to
   `d+1`. Save the best predecessor heading for each `(cell, heading)` state.
4. Select the target heading with the fewest turns, then follow saved parent
   headings backward to the start and reverse the collected cells.

This separates the priorities cleanly: BFS fixes the minimum move count first;
the heading-aware dynamic pass only chooses among paths with that same count.
