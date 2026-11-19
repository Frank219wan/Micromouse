#include "maze.h"
#include "mms.h"

#include <assert.h>
#include <stdio.h>

int main(void) {
    /* 非法位置/方向必须在发送任何动作命令之前被拒绝。 */
    Maze invalid;
    maze_init(&invalid);
    invalid.mouse.x = -1;
    assert(!mms_sense(&invalid));
    assert(!mms_turn_left(&invalid));
    assert(!mms_turn_right(&invalid));
    assert(!mms_forward(&invalid));
    invalid.mouse.x = 0;
    invalid.heading = (Direction)4;
    assert(!mms_sense(&invalid));
    assert(!mms_turn_left(&invalid));
    assert(!mms_turn_right(&invalid));
    assert(!mms_forward(&invalid));

    Maze maze;
    maze_init(&maze);
    if (!mms_sense(&maze)) {
        assert(maze.mouse.x == 0 && maze.mouse.y == 0);
        assert(maze.heading == NORTH);
        assert(maze.cells[0][0].wall[NORTH] == UNKNOWN);
        assert(maze.cells[0][0].wall[EAST] == UNKNOWN);
        assert(!maze.cells[1][0].visited);
        return 1;
    }
    if (!mms_forward(&maze)) {
        assert(maze.mouse.x == 0 && maze.mouse.y == 0);
        assert(maze.heading == NORTH);
        assert(!maze.cells[1][0].visited);
        return 2;
    }
    assert(maze.mouse.x == 0 && maze.mouse.y == 1);
    if (!mms_turn_right(&maze)) {
        assert(maze.heading == NORTH);
        return 3;
    }
    assert(maze.heading == EAST);
    if (!mms_sense(&maze)) return 4;
    if (!mms_forward(&maze)) return 5;
    assert(maze.mouse.x == 1 && maze.mouse.y == 1);
    if (!mms_turn_left(&maze)) {
        assert(maze.heading == EAST);
        assert(maze.mouse.x == 1 && maze.mouse.y == 1);
        return 6;
    }
    assert(maze.heading == NORTH);
    fprintf(stderr, "PASS: acknowledged movement ends at (1,1), facing north\n");
    return 0;
}
