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

/* Find a shortest path using only known-open edges. The path excludes start
 * and includes target. A zero-length path is valid when start == target.
 * Returns false for invalid coordinates, no known route, or insufficient
 * output capacity. */
bool task3_find_path(const Maze *maze, Position start, Position target,
                    Position *path, size_t path_capacity,
                    size_t *path_length);

/* Follow a BFS route to target, sensing each cell entered and collecting only
 * the next package in order. Requires mms_check_dimensions() and an initial
 * mms_sense() to have succeeded. */
bool task3_go_to(Maze *maze, Task3Mission *mission, Position target);

/* Collect remaining packages in order, then travel to the drop-off. */
bool task3_complete_delivery(Maze *maze, Task3Mission *mission);

#endif
