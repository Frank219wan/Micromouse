#include "MazeDfs.h"
#include "task1/mms.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

static bool parse_coordinate(const char *text, int *out) {
    char *end;
    errno = 0;
    long value = strtol(text, &end, 10);
    if (errno != 0 || *text == '\0' || *end != '\0' ||
        value < 0 || value >= MAZE_SIZE) return false;
    *out = (int)value;
    return true;
}

int main(int argc, char **argv) {
    if ((argc - 1) % 2 != 0 || argc - 1 > 2 * MAZE_DFS_CAPACITY) {
        fprintf(stderr, "Usage: micromouse [package_x package_y]...\n");
        return 2;
    }
    Position packages[MAZE_DFS_CAPACITY];
    size_t count = (size_t)(argc - 1) / 2;
    for (size_t i = 0; i < count; ++i)
        if (!parse_coordinate(argv[1 + 2 * i], &packages[i].x) ||
            !parse_coordinate(argv[2 + 2 * i], &packages[i].y)) {
            fprintf(stderr, "Invalid package coordinate at index %zu\n", i);
            return 2;
        }

    Maze maze;
    maze_init(&maze);
    MazeDfs dfs;
    if (!maze_dfs_init(&dfs, &maze, packages, count) || !mms_check_dimensions())
        return 2;
    while (maze_dfs_step(&dfs) == MAZE_DFS_RUNNING) { }
    fprintf(stderr, "DFS status=%d position=(%d,%d) heading=%d packages=%zu/%zu drop=%d\n",
            dfs.status, maze.mouse.x, maze.mouse.y, maze.heading,
            dfs.next_package, dfs.package_count, maze_dfs_drop_discovered(&dfs));
    /* Member 3 will use dfs.maze and package progress for BFS and delivery. */
    return dfs.status == MAZE_DFS_ACTION_FAILED ||
           dfs.status == MAZE_DFS_INVALID_STATE ? 1 : 0;
}
