#include "task3_bfs.h"

#include "mms.h"

static bool same_position(Position first, Position second)
{
    return first.x == second.x && first.y == second.y;
}

static bool valid_position(Position position)
{
    return maze_in_bounds(position.x, position.y);
}

bool task3_find_path(const Maze *maze, Position start, Position target,
                    Position *path, size_t path_capacity,
                    size_t *path_length)
{
    Position queue[MAZE_SIZE * MAZE_SIZE];
    Position parent[MAZE_SIZE][MAZE_SIZE];
    bool discovered[MAZE_SIZE][MAZE_SIZE] = {{false}};
    size_t head = 0;
    size_t tail = 0;
    Position reverse_path[MAZE_SIZE * MAZE_SIZE];
    size_t length = 0;

    if (path_length == NULL) return false;
    *path_length = 0;

    if (maze == NULL || !valid_position(start) || !valid_position(target) ||
        (path_capacity > 0 && path == NULL)) {
        return false;
    }
    if (same_position(start, target)) return true;

    for (int y = 0; y < MAZE_SIZE; ++y) {
        for (int x = 0; x < MAZE_SIZE; ++x) {
            parent[y][x].x = -1;
            parent[y][x].y = -1;
        }
    }

    queue[tail++] = start;
    discovered[start.y][start.x] = true;
    parent[start.y][start.x] = start;

    while (head < tail && !discovered[target.y][target.x]) {
        Position current = queue[head++];
        Position neighbors[4];
        size_t neighbor_count = maze_neighbors(
            maze, current.x, current.y, false, neighbors);

        for (size_t i = 0; i < neighbor_count; ++i) {
            Position next = neighbors[i];
            if (!valid_position(next) || discovered[next.y][next.x]) continue;

            discovered[next.y][next.x] = true;
            parent[next.y][next.x] = current;
            queue[tail++] = next;
            if (same_position(next, target)) break;
        }
    }

    if (!discovered[target.y][target.x]) return false;

    for (Position current = target; !same_position(current, start);
         current = parent[current.y][current.x]) {
        if (length >= MAZE_SIZE * MAZE_SIZE ||
            parent[current.y][current.x].x < 0 ||
            parent[current.y][current.x].y < 0) {
            return false;
        }
        reverse_path[length++] = current;
    }

    if (length > path_capacity || (length > 0 && path == NULL)) return false;

    for (size_t i = 0; i < length; ++i)
        path[i] = reverse_path[length - 1 - i];
    *path_length = length;
    return true;
}

static bool mission_is_valid(const Maze *maze, const Task3Mission *mission)
{
    if (maze == NULL || mission == NULL ||
        mission->next_package > mission->package_count ||
        (mission->package_count > 0 && mission->packages == NULL)) {
        return false;
    }

    for (size_t i = 0; i < mission->package_count; ++i) {
        if (!valid_position(mission->packages[i])) return false;
    }
    return valid_position(mission->drop_off);
}

static void collect_package_here(const Maze *maze, Task3Mission *mission)
{
    while (mission->next_package < mission->package_count &&
           same_position(maze->mouse,
                         mission->packages[mission->next_package])) {
        ++mission->next_package;
    }
}

static bool direction_between(Position from, Position to, Direction *direction)
{
    if (direction == NULL) return false;
    if (to.x == from.x && to.y == from.y + 1) {
        *direction = NORTH;
    } else if (to.x == from.x + 1 && to.y == from.y) {
        *direction = EAST;
    } else if (to.x == from.x && to.y == from.y - 1) {
        *direction = SOUTH;
    } else if (to.x == from.x - 1 && to.y == from.y) {
        *direction = WEST;
    } else {
        return false;
    }
    return true;
}

static bool turn_left(Maze *maze, Task3Mission *mission)
{
    if (!mms_turn_left(maze)) return false;
    ++mission->turns;
    return true;
}

static bool turn_right(Maze *maze, Task3Mission *mission)
{
    if (!mms_turn_right(maze)) return false;
    ++mission->turns;
    return true;
}

static bool face_direction(Maze *maze, Task3Mission *mission,
                           Direction desired)
{
    if (!maze_valid_direction(maze->heading) ||
        !maze_valid_direction(desired)) {
        return false;
    }

    while (maze->heading != desired) {
        if (maze_right(maze->heading) == desired) {
            if (!turn_right(maze, mission)) return false;
        } else if (maze_left(maze->heading) == desired) {
            if (!turn_left(maze, mission)) return false;
        } else if (maze_opposite(maze->heading) == desired) {
            /* A 180-degree turn is two acknowledged 90-degree turns. */
            if (!turn_right(maze, mission) ||
                !turn_right(maze, mission)) {
                return false;
            }
        } else {
            return false;
        }
    }
    return true;
}

bool task3_go_to(Maze *maze, Task3Mission *mission, Position target)
{
    Position path[MAZE_SIZE * MAZE_SIZE];
    size_t path_length = 0;

    if (!mission_is_valid(maze, mission) || !valid_position(maze->mouse) ||
        !valid_position(target)) {
        return false;
    }

    collect_package_here(maze, mission);
    if (!task3_find_path(maze, maze->mouse, target, path,
                         MAZE_SIZE * MAZE_SIZE, &path_length)) {
        return false;
    }

    for (size_t i = 0; i < path_length; ++i) {
        Direction desired;
        if (mission->moves >= mission->max_moves ||
            !direction_between(maze->mouse, path[i], &desired) ||
            !face_direction(maze, mission, desired)) {
            return false;
        }

        if (!mms_forward(maze)) return false;
        ++mission->moves;
        collect_package_here(maze, mission);

        /* mms_forward records position after ack; sense the new cell before
         * planning any later movement. */
        if (!mms_sense(maze)) return false;
    }

    return same_position(maze->mouse, target);
}

bool task3_complete_delivery(Maze *maze, Task3Mission *mission)
{
    if (!mission_is_valid(maze, mission)) return false;

    while (mission->next_package < mission->package_count) {
        size_t before = mission->next_package;
        Position target = mission->packages[before];

        if (!task3_go_to(maze, mission, target) ||
            mission->next_package == before) {
            return false;
        }
    }

    return task3_go_to(maze, mission, mission->drop_off);
}
