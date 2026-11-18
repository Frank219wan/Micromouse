#include "demo.h"
#include "maze.h"
#include "mms.h"

#include <stdio.h>

int task1_run_demo(void) {
    Maze maze;
    maze_init(&maze);
    if (!mms_check_dimensions() || !mms_sense(&maze)) return 1;

    Position neighbors[4];
    size_t count = maze_neighbors(&maze, maze.mouse.x, maze.mouse.y,
                                  true, neighbors);
    fprintf(stderr, "Task 1 ready: position=(%d,%d), heading=%d\n",
            maze.mouse.x, maze.mouse.y, maze.heading);
    fprintf(stderr, "Known open, unvisited neighbors: %zu\n", count);
    for (size_t i = 0; i < count; ++i)
        fprintf(stderr, "  (%d,%d)\n", neighbors[i].x, neighbors[i].y);

    /* 组员在这里接入决策：查询地图后选择动作，检查 mms_* 返回值。
     * 每进入一个新格，再调用 mms_sense；不要直接改位置或朝向。 */
    return 0;
}
