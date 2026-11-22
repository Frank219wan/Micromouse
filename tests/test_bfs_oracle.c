#include "task3_bfs.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* Independent Bellman-Ford oracle on 4x4 heading states. Test-only. */
bool mms_turn_left(Maze *maze) { (void)maze; return false; }
bool mms_turn_right(Maze *maze) { (void)maze; return false; }
bool mms_forward(Maze *maze) { (void)maze; return false; }
bool mms_sense(Maze *maze) { (void)maze; return false; }

static uint32_t next_random(uint32_t *seed) {
    *seed ^= *seed << 13;
    *seed ^= *seed >> 17;
    *seed ^= *seed << 5;
    return *seed;
}

static int cost(Direction from, Direction to) {
    int delta = (to - from + 4) % 4;
    return delta == 2 ? 2 : delta == 0 ? 0 : 1;
}

static bool oracle(const Maze *maze, Position goal, Direction heading,
                   int *moves, int *turns) {
    int dist[4][4][4], bends[4][4][4];
    for (int y = 0; y < 4; ++y)
        for (int x = 0; x < 4; ++x)
            for (int h = 0; h < 4; ++h)
                dist[y][x][h] = bends[y][x][h] = 10000;
    dist[0][0][heading] = bends[0][0][heading] = 0;
    for (int pass = 0; pass < 64; ++pass)
        for (int y = 0; y < 4; ++y)
            for (int x = 0; x < 4; ++x)
                for (int h = 0; h < 4; ++h) {
                    if (dist[y][x][h] == 10000) continue;
                    for (int d = 0; d < 4; ++d) {
                        Position next;
                        if (!maze_can_move(maze, x, y, (Direction)d) ||
                            !maze_neighbor(x, y, (Direction)d, &next) ||
                            next.x >= 4 || next.y >= 4) continue;
                        int new_moves = dist[y][x][h] + 1;
                        int new_turns = bends[y][x][h] +
                            cost((Direction)h, (Direction)d);
                        if (new_moves < dist[next.y][next.x][d] ||
                            (new_moves == dist[next.y][next.x][d] &&
                             new_turns < bends[next.y][next.x][d])) {
                            dist[next.y][next.x][d] = new_moves;
                            bends[next.y][next.x][d] = new_turns;
                        }
                    }
                }
    *moves = *turns = 10000;
    for (int h = 0; h < 4; ++h)
        if (dist[goal.y][goal.x][h] < *moves ||
            (dist[goal.y][goal.x][h] == *moves &&
             bends[goal.y][goal.x][h] < *turns)) {
            *moves = dist[goal.y][goal.x][h];
            *turns = bends[goal.y][goal.x][h];
        }
    return *moves != 10000;
}

int main(void) {
    uint32_t seed = 0x2132026u;
    int checked = 0;
    for (int map = 0; map < 60; ++map) {
        Maze maze;
        maze_init(&maze);
        for (int y = 0; y < 4; ++y)
            for (int x = 0; x < 4; ++x) {
                if (x < 3 && next_random(&seed) % 100 < 65 &&
                    !maze_update_edge(&maze, x, y, EAST, OPEN)) return 1;
                if (y < 3 && next_random(&seed) % 100 < 65 &&
                    !maze_update_edge(&maze, x, y, NORTH, OPEN)) return 1;
            }
        Maze snapshot = maze;
        for (int start_heading = 0; start_heading < 4; ++start_heading)
            for (int y = 0; y < 4; ++y)
                for (int x = 0; x < 4; ++x) {
                    Position target = {x, y};
                    Position path[256];
                    size_t length = 999;
                    int expected_moves, expected_turns;
                    bool reachable = oracle(&maze, target,
                                            (Direction)start_heading,
                                            &expected_moves, &expected_turns);
                    Task3PathStatus result = task3_find_path_oriented(
                        &maze, (Position){0, 0}, (Direction)start_heading,
                        target, path, 256, &length);
                    if ((!reachable && result != TASK3_PATH_UNREACHABLE) ||
                        (reachable && (result != TASK3_PATH_FOUND ||
                                       length != (size_t)expected_moves))) {
                        fprintf(stderr, "BFS length mismatch map=%d goal=%d,%d heading=%d\n",
                                map, x, y, start_heading);
                        return 1;
                    }
                    Position current = {0, 0};
                    Direction heading = (Direction)start_heading;
                    int turns = 0;
                    for (size_t i = 0; i < length && reachable; ++i) {
                        Direction direction = NORTH;
                        bool valid = false;
                        for (int d = 0; d < 4; ++d) {
                            Position neighbor;
                            if (maze_neighbor(current.x, current.y, (Direction)d,
                                              &neighbor) &&
                                neighbor.x == path[i].x &&
                                neighbor.y == path[i].y &&
                                maze_can_move(&maze, current.x, current.y,
                                              (Direction)d)) {
                                direction = (Direction)d;
                                valid = true;
                                break;
                            }
                        }
                        if (!valid) return 1;
                        turns += cost(heading, direction);
                        heading = direction;
                        current = path[i];
                    }
                    if (reachable && (turns != expected_turns ||
                                      current.x != x || current.y != y)) {
                        fprintf(stderr, "BFS turn mismatch map=%d goal=%d,%d heading=%d\n",
                                map, x, y, start_heading);
                        return 1;
                    }
                    ++checked;
                }
        if (memcmp(&maze, &snapshot, sizeof maze) != 0) return 1;
    }
    printf("PASS: %d independent heading-state oracle comparisons\n", checked);
    return 0;
}
