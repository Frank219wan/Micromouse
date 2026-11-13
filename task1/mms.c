#include "mms.h"
#include "API.h"

#include <stdio.h>

static bool valid_pose(const Maze *maze) {
    return maze != NULL && maze_in_bounds(maze->mouse.x, maze->mouse.y) &&
           maze_valid_direction(maze->heading);
}

bool mms_check_dimensions(void) {
    if (API_mazeWidth() != MAZE_SIZE || API_mazeHeight() != MAZE_SIZE) {
        fprintf(stderr, "MMS: expected a 16 x 16 maze\n");
        return false;
    }
    return true;
}

bool mms_sense(Maze *maze) {
    if (!valid_pose(maze)) return false;
    int front = API_wallFront();
    if (front < 0) return false;
    int left = API_wallLeft();
    if (left < 0) return false;
    int right = API_wallRight();
    if (right < 0) return false;
    /* 三项读数都有效后才写入地图；错误绝不能转换成 OPEN。 */
    if (!maze_observe(maze, front == 1, left == 1, right == 1)) {
        fprintf(stderr, "MMS: sensor readings conflict with the recorded map\n");
        return false;
    }
    return mms_display_cell(maze, maze->mouse.x, maze->mouse.y);
}

bool mms_turn_left(Maze *maze) {
    if (!valid_pose(maze) || !API_turnLeft()) return false;
    maze_record_left_turn(maze);
    return true;
}

bool mms_turn_right(Maze *maze) {
    if (!valid_pose(maze) || !API_turnRight()) return false;
    maze_record_right_turn(maze);
    return true;
}

bool mms_forward(Maze *maze) {
    if (!valid_pose(maze)) return false;
    if (!maze_can_move(maze, maze->mouse.x, maze->mouse.y, maze->heading)) {
        fprintf(stderr, "MMS: forward edge is not a known open passage\n");
        return false;
    }
    if (!API_moveForward()) return false;
    return maze_record_forward(maze);
}

bool mms_display_cell(const Maze *maze, int x, int y) {
    static const char DIRECTIONS[4] = {'n', 'e', 's', 'w'};
    const Cell *cell = maze_cell(maze, x, y);
    if (cell == NULL) return false;
    for (int d = 0; d < 4; ++d) {
        if (cell->wall[d] == WALL) {
            if (!API_setWall(x, y, DIRECTIONS[d])) return false;
        } else if (cell->wall[d] == OPEN) {
            if (!API_clearWall(x, y, DIRECTIONS[d])) return false;
        }
    }
    return !cell->visited || API_setColor(x, y, 'g');
}
