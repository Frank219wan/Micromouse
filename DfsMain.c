#include "API.h"
#include "Dfs.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>

static bool wall_front(void *ctx) { (void)ctx; return API_wallFront() != 0; }
static bool wall_left(void *ctx) { (void)ctx; return API_wallLeft() != 0; }
static bool wall_right(void *ctx) { (void)ctx; return API_wallRight() != 0; }
static bool move_forward(void *ctx) { (void)ctx; return API_moveForward() != 0; }
static void turn_left(void *ctx) { (void)ctx; API_turnLeft(); }
static void turn_right(void *ctx) { (void)ctx; API_turnRight(); }
static void set_wall(void *ctx, int x, int y, DfsDirection direction) {
    (void)ctx;
    API_setWall(x, y, "nesw"[direction]);
}
static void set_color(void *ctx, int x, int y, char color) {
    (void)ctx;
    API_setColor(x, y, color);
}

static bool parse_coordinate(const char *text, int *value) {
    char *end;
    errno = 0;
    long number = strtol(text, &end, 10);
    if (errno || *text == '\0' || *end != '\0' || number < 0 || number >= DFS_WIDTH)
        return false;
    *value = (int)number;
    return true;
}

int main(int argc, char **argv) {
    if ((argc - 1) % 2 != 0 || argc - 1 > 2 * DFS_CELLS) {
        fprintf(stderr, "Usage: micromouse-dfs [package_x package_y]...\n");
        return 2;
    }
    DfsPoint packages[DFS_CELLS];
    size_t count = (size_t)(argc - 1) / 2;
    for (size_t i = 0; i < count; ++i)
        if (!parse_coordinate(argv[1 + 2 * i], &packages[i].x) ||
            !parse_coordinate(argv[2 + 2 * i], &packages[i].y)) {
            fprintf(stderr, "Invalid package coordinate at index %zu\n", i);
            return 2;
        }
    DfsOps ops = { NULL, wall_front, wall_left, wall_right, move_forward,
                   turn_left, turn_right, set_wall, set_color };
    DfsState state;
    if (!dfs_init(&state, ops, packages, count)) return 2;
    if (API_mazeWidth() != DFS_WIDTH || API_mazeHeight() != DFS_HEIGHT) {
        fprintf(stderr, "DFS requires a 16x16 maze\n");
        return 2;
    }
    while (dfs_step(&state) == DFS_RUNNING) { }
    fprintf(stderr, "DFS status=%d position=(%d,%d) heading=%c packages=%zu/%zu\n",
            state.status, state.position.x, state.position.y,
            "NESW"[state.direction], state.next_package, state.package_count);
    /* The BFS owner will consume state and navigate remaining targets. */
    return state.status == DFS_MOVE_FAILED || state.status == DFS_INVALID_INPUT ? 1 : 0;
}
