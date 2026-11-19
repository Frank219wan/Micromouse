#ifndef TASK3_BFS_H
#define TASK3_BFS_H

#include "maze.h"

#include <stdbool.h>
#include <stddef.h>

/* Mission-wide state shared by Task 3 calls. moves counts successful forward
 * actions; turns counts successful 90-degree turns. */
typedef struct {
    const Position *packages;
    size_t package_count;
    size_t next_package;
    Position drop_off;
    size_t max_moves;
    size_t moves;
    size_t turns;
} Task3Mission;

typedef enum {
    TASK3_PATH_FOUND = 0,
    TASK3_PATH_UNREACHABLE,
    TASK3_PATH_INVALID_INPUT,
    TASK3_PATH_BUFFER_TOO_SMALL
} Task3PathStatus;

typedef enum {
    TASK3_REACHED = 0,
    TASK3_NO_KNOWN_ROUTE,
    TASK3_MOVE_LIMIT_REACHED,
    TASK3_ACTION_FAILED,
    TASK3_INVALID_STATE
} Task3Status;

/* Plan on known OPEN edges only. Minimize moves first, then acknowledged
 * 90-degree turns using start_heading as the initial orientation. The path
 * excludes start and includes target. A zero-length route is valid when
 * start == target. No Maze fields are modified. */
Task3PathStatus task3_find_path_oriented(
    const Maze *maze, Position start, Direction start_heading, Position target,
    Position *path, size_t path_capacity, size_t *path_length);

/* Find a shortest path using only known-open edges. The path excludes start
 * and includes target. A zero-length path is valid when start == target.
 * Uses maze->heading to break equal-move ties by fewer turns. Returns false
 * for invalid input, no known route, or insufficient output capacity. */
bool task3_find_path(const Maze *maze, Position start, Position target,
                    Position *path, size_t path_capacity,
                    size_t *path_length);

/* Follow a freshly planned path from the current mouse pose. Call this again
 * after new map information or a recoverable no-route result to replan.
 * TASK3_NO_KNOWN_ROUTE means no physical action was taken and lets the mission
 * scheduler choose another exploration action. Action/sensor failures can
 * occur after partial progress; the shared Maze remains authoritative. */
Task3Status task3_go_to_status(Maze *maze, Task3Mission *mission,
                               Position target);

/* Follow a BFS route to target, sensing each cell entered and collecting only
 * the next package in order. Requires mms_check_dimensions() and an initial
 * mms_sense() to have succeeded. Convenience wrapper for status API. */
bool task3_go_to(Maze *maze, Task3Mission *mission, Position target);

/* Collect remaining packages in order, then travel to the drop-off. */
Task3Status task3_complete_delivery_status(Maze *maze, Task3Mission *mission);
bool task3_complete_delivery(Maze *maze, Task3Mission *mission);

#endif
