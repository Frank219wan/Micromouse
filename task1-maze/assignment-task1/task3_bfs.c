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

static size_t turn_cost(Direction from, Direction to)
{
    if (from == to) return 0;
    return maze_opposite(from) == to ? 2 : 1;
}

Task3PathStatus task3_find_path_oriented(
    const Maze *maze, Position start, Direction start_heading, Position target,
    Position *path, size_t path_capacity, size_t *path_length)
{
    Position queue[MAZE_SIZE * MAZE_SIZE];
    Position reverse_path[MAZE_SIZE * MAZE_SIZE];
    int distance[MAZE_SIZE][MAZE_SIZE];
    size_t turns[MAZE_SIZE][MAZE_SIZE][4];
    int parent_heading[MAZE_SIZE][MAZE_SIZE][4];
    size_t head = 0;
    size_t tail = 0;
    size_t length = 0;
    const size_t unreachable_turns = (size_t)-1;

    if (path_length == NULL) return TASK3_PATH_INVALID_INPUT;
    *path_length = 0;

    if (maze == NULL || !valid_position(start) || !valid_position(target) ||
        !maze_valid_direction(start_heading) ||
        (path_capacity > 0 && path == NULL)) {
        return TASK3_PATH_INVALID_INPUT;
    }
    if (same_position(start, target)) return TASK3_PATH_FOUND;

    for (int y = 0; y < MAZE_SIZE; ++y) {
        for (int x = 0; x < MAZE_SIZE; ++x) {
            distance[y][x] = -1;
            for (int direction = NORTH; direction <= WEST; ++direction) {
                turns[y][x][direction] = unreachable_turns;
                parent_heading[y][x][direction] = -1;
            }
        }
    }

    queue[tail++] = start;
    distance[start.y][start.x] = 0;
    turns[start.y][start.x][start_heading] = 0;

    /* First pass: ordinary BFS gives the minimum move distance to each cell. */
    while (head < tail) {
        Position current = queue[head++];
        Position neighbors[4];
        size_t neighbor_count = maze_neighbors(
            maze, current.x, current.y, false, neighbors);

        for (size_t i = 0; i < neighbor_count; ++i) {
            Position next = neighbors[i];
            if (!valid_position(next) || distance[next.y][next.x] >= 0) continue;

            distance[next.y][next.x] = distance[current.y][current.x] + 1;
            queue[tail++] = next;
        }
    }

    if (distance[target.y][target.x] < 0) return TASK3_PATH_UNREACHABLE;

    /* Second pass: optimize turns only over edges that advance one BFS layer.
     * That shortest-path graph is a DAG, so queue order is a valid DP order. */
    for (size_t i = 0; i < tail; ++i) {
        Position current = queue[i];
        for (int heading = NORTH; heading <= WEST; ++heading) {
            size_t current_turns = turns[current.y][current.x][heading];
            if (current_turns == unreachable_turns) continue;

            for (int move_direction = NORTH; move_direction <= WEST;
                 ++move_direction) {
                Position next;
                if (!maze_neighbor(current.x, current.y,
                                   (Direction)move_direction, &next) ||
                    !maze_can_move(maze, current.x, current.y,
                                   (Direction)move_direction) ||
                    distance[next.y][next.x] !=
                        distance[current.y][current.x] + 1) {
                    continue;
                }

                size_t candidate = current_turns +
                    turn_cost((Direction)heading, (Direction)move_direction);
                if (candidate < turns[next.y][next.x][move_direction]) {
                    turns[next.y][next.x][move_direction] = candidate;
                    parent_heading[next.y][next.x][move_direction] = heading;
                }
            }
        }
    }

    int best_heading = -1;
    size_t best_turns = unreachable_turns;
    for (int heading = NORTH; heading <= WEST; ++heading) {
        if (turns[target.y][target.x][heading] < best_turns) {
            best_turns = turns[target.y][target.x][heading];
            best_heading = heading;
        }
    }
    if (best_heading < 0) return TASK3_PATH_UNREACHABLE;

    Position current = target;
    int heading = best_heading;
    while (!same_position(current, start)) {
        Position previous;
        int previous_heading = parent_heading[current.y][current.x][heading];
        if (length >= MAZE_SIZE * MAZE_SIZE || previous_heading < NORTH ||
            previous_heading > WEST ||
            !maze_neighbor(current.x, current.y,
                           maze_opposite((Direction)heading), &previous)) {
            return TASK3_PATH_INVALID_INPUT;
        }
        reverse_path[length++] = current;
        current = previous;
        heading = previous_heading;
    }

    if (length > path_capacity || path == NULL)
        return TASK3_PATH_BUFFER_TOO_SMALL;

    for (size_t i = 0; i < length; ++i)
        path[i] = reverse_path[length - 1 - i];
    *path_length = length;
    return TASK3_PATH_FOUND;
}

bool task3_find_path(const Maze *maze, Position start, Position target,
                    Position *path, size_t path_capacity,
                    size_t *path_length)
{
    if (maze == NULL) {
        if (path_length != NULL) *path_length = 0;
        return false;
    }
    return task3_find_path_oriented(maze, start, maze->heading, target,
                                    path, path_capacity, path_length) ==
           TASK3_PATH_FOUND;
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

Task3Status task3_go_to_status(Maze *maze, Task3Mission *mission,
                               Position target)
{
    Position path[MAZE_SIZE * MAZE_SIZE];
    size_t path_length = 0;

    if (!mission_is_valid(maze, mission) || !valid_position(maze->mouse) ||
        !valid_position(target)) {
        return TASK3_INVALID_STATE;
    }

    collect_package_here(maze, mission);
    Task3PathStatus path_status = task3_find_path_oriented(
        maze, maze->mouse, maze->heading, target, path,
        MAZE_SIZE * MAZE_SIZE, &path_length);
    if (path_status == TASK3_PATH_UNREACHABLE)
        return TASK3_NO_KNOWN_ROUTE;
    if (path_status != TASK3_PATH_FOUND)
        return TASK3_INVALID_STATE;

    for (size_t i = 0; i < path_length; ++i) {
        Direction desired;
        if (mission->moves >= mission->max_moves)
            return TASK3_MOVE_LIMIT_REACHED;
        if (!direction_between(maze->mouse, path[i], &desired))
            return TASK3_INVALID_STATE;
        if (!face_direction(maze, mission, desired))
            return TASK3_ACTION_FAILED;

        if (!mms_forward(maze)) return TASK3_ACTION_FAILED;
        ++mission->moves;
        collect_package_here(maze, mission);

        /* mms_forward records position after ack; sense the new cell before
         * planning any later movement. */
        if (!mms_sense(maze)) return TASK3_ACTION_FAILED;
    }

    return same_position(maze->mouse, target) ? TASK3_REACHED
                                               : TASK3_INVALID_STATE;
}

bool task3_go_to(Maze *maze, Task3Mission *mission, Position target)
{
    return task3_go_to_status(maze, mission, target) == TASK3_REACHED;
}

Task3Status task3_complete_delivery_status(Maze *maze,
                                           Task3Mission *mission)
{
    if (!mission_is_valid(maze, mission)) return TASK3_INVALID_STATE;

    while (mission->next_package < mission->package_count) {
        size_t before = mission->next_package;
        Position target = mission->packages[before];

        Task3Status status = task3_go_to_status(maze, mission, target);
        if (status != TASK3_REACHED) return status;
        if (mission->next_package == before) return TASK3_INVALID_STATE;
    }

    return task3_go_to_status(maze, mission, mission->drop_off);
}

bool task3_complete_delivery(Maze *maze, Task3Mission *mission)
{
    return task3_complete_delivery_status(maze, mission) == TASK3_REACHED;
}
