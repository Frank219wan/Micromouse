#include "maze.h"

static const int DX[4] = {0, 1, 0, -1};
static const int DY[4] = {1, 0, -1, 0};

bool maze_valid_direction(Direction direction) {
    return direction >= NORTH && direction <= WEST;
}

bool maze_in_bounds(int x, int y) {
    return x >= 0 && x < MAZE_SIZE && y >= 0 && y < MAZE_SIZE;
}

Direction maze_left(Direction direction) {
    return (Direction)((direction + 3) % 4);
}

Direction maze_right(Direction direction) {
    return (Direction)((direction + 1) % 4);
}

Direction maze_opposite(Direction direction) {
    return (Direction)((direction + 2) % 4);
}

void maze_init(Maze *maze) {
    if (maze == NULL) return;
    for (int y = 0; y < MAZE_SIZE; ++y) {
        for (int x = 0; x < MAZE_SIZE; ++x) {
            maze->cells[y][x].visited = false;
            for (int d = 0; d < 4; ++d) {
                maze->cells[y][x].wall[d] = UNKNOWN;
            }
        }
    }
    for (int i = 0; i < MAZE_SIZE; ++i) {
        maze->cells[0][i].wall[SOUTH] = WALL;
        maze->cells[MAZE_SIZE - 1][i].wall[NORTH] = WALL;
        maze->cells[i][0].wall[WEST] = WALL;
        maze->cells[i][MAZE_SIZE - 1].wall[EAST] = WALL;
    }
    maze->mouse = (Position){0, 0};
    maze->heading = NORTH;
    maze->cells[0][0].visited = true;
}

bool maze_neighbor(int x, int y, Direction direction, Position *result) {
    if (result == NULL || !maze_in_bounds(x, y) ||
        !maze_valid_direction(direction)) return false;
    int nx = x + DX[direction];
    int ny = y + DY[direction];
    if (!maze_in_bounds(nx, ny)) return false;
    *result = (Position){nx, ny};
    return true;
}

const Cell *maze_cell(const Maze *maze, int x, int y) {
    if (maze == NULL || !maze_in_bounds(x, y)) return NULL;
    return &maze->cells[y][x];
}

bool maze_update_edge(Maze *maze, int x, int y,
                      Direction direction, EdgeState state) {
    if (maze == NULL || !maze_in_bounds(x, y) ||
        !maze_valid_direction(direction) ||
        (state != OPEN && state != WALL)) return false;

    Position next;
    bool has_neighbor = maze_neighbor(x, y, direction, &next);
    if (!has_neighbor && state == OPEN) return false;
    EdgeState old = maze->cells[y][x].wall[direction];
    if (old != UNKNOWN && old != state) return false;
    Direction opposite = maze_opposite(direction);
    if (has_neighbor) {
        EdgeState other = maze->cells[next.y][next.x].wall[opposite];
        if (other != UNKNOWN && other != state) return false;
    }
    /* Validate both sides before changing either side. */
    maze->cells[y][x].wall[direction] = state;
    if (has_neighbor) maze->cells[next.y][next.x].wall[opposite] = state;
    return true;
}

bool maze_observe(Maze *maze, bool front_wall, bool left_wall, bool right_wall) {
    if (maze == NULL || !maze_in_bounds(maze->mouse.x, maze->mouse.y) ||
        !maze_valid_direction(maze->heading)) return false;
    /* A small fixed-size copy prevents a bad reading leaving a partial update. */
    Maze updated = *maze;
    int x = maze->mouse.x;
    int y = maze->mouse.y;
    if (!maze_update_edge(&updated, x, y, maze->heading,
                          front_wall ? WALL : OPEN) ||
        !maze_update_edge(&updated, x, y, maze_left(maze->heading),
                          left_wall ? WALL : OPEN) ||
        !maze_update_edge(&updated, x, y, maze_right(maze->heading),
                          right_wall ? WALL : OPEN)) return false;
    updated.cells[y][x].visited = true;
    *maze = updated;
    return true;
}

bool maze_can_move(const Maze *maze, int x, int y, Direction direction) {
    Position next;
    if (maze == NULL || !maze_neighbor(x, y, direction, &next)) return false;
    return maze->cells[y][x].wall[direction] == OPEN &&
           maze->cells[next.y][next.x].wall[maze_opposite(direction)] == OPEN;
}

size_t maze_neighbors(const Maze *maze, int x, int y,
                      bool unvisited_only, Position output[4]) {
    if (maze == NULL || output == NULL || !maze_in_bounds(x, y)) return 0;
    size_t count = 0;
    for (int d = NORTH; d <= WEST; ++d) {
        Position next;
        if (maze_can_move(maze, x, y, (Direction)d) &&
            maze_neighbor(x, y, (Direction)d, &next) &&
            (!unvisited_only || !maze->cells[next.y][next.x].visited)) {
            output[count++] = next;
        }
    }
    return count;
}

void maze_record_left_turn(Maze *maze) {
    if (maze != NULL && maze_valid_direction(maze->heading))
        maze->heading = maze_left(maze->heading);
}

void maze_record_right_turn(Maze *maze) {
    if (maze != NULL && maze_valid_direction(maze->heading))
        maze->heading = maze_right(maze->heading);
}

bool maze_record_forward(Maze *maze) {
    if (maze == NULL || !maze_can_move(maze, maze->mouse.x, maze->mouse.y,
                                     maze->heading)) return false;
    Position next;
    if (!maze_neighbor(maze->mouse.x, maze->mouse.y, maze->heading, &next))
        return false;
    maze->mouse = next;
    maze->cells[next.y][next.x].visited = true;
    return true;
}
