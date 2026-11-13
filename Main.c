#include "Mission.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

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
    int first_package = 1;
    size_t max_moves = (size_t)-1;
    if (argc > 1 && strcmp(argv[1], "--max-moves") == 0) {
        if (argc < 3 || argv[2][0] == '-' || argv[2][0] == '\0') {
            fprintf(stderr, "Invalid move limit\n");
            return 2;
        }
        char *end;
        errno = 0;
        unsigned long long parsed = strtoull(argv[2], &end, 10);
        if (errno != 0 || *end != '\0' || parsed > SIZE_MAX) {
            fprintf(stderr, "Invalid move limit\n");
            return 2;
        }
        max_moves = (size_t)parsed;
        first_package = 3;
    }
    if ((argc - first_package) % 2 != 0 ||
        argc - first_package > 2 * MAZE_DFS_CAPACITY) {
        fprintf(stderr, "Usage: micromouse [--max-moves N] [package_x package_y]...\n");
        return 2;
    }
    Position packages[MAZE_DFS_CAPACITY];
    size_t count = (size_t)(argc - first_package) / 2;
    for (size_t i = 0; i < count; ++i)
        if (!parse_coordinate(argv[first_package + 2 * i], &packages[i].x) ||
            !parse_coordinate(argv[first_package + 2 * i + 1], &packages[i].y)) {
            fprintf(stderr, "Invalid package coordinate at index %zu\n", i);
            return 2;
        }

    MissionState mission;
    if (!mission_init(&mission, packages, count, max_moves))
        return 2;
    MissionStatus result = mission_run(&mission);
    fprintf(stderr,
            "Mission status=%d complete=%d DFS status=%d "
            "DFS moves=%zu BFS moves=%zu total moves=%zu "
            "DFS turns=%zu BFS turns=%zu total turns=%zu "
            "packages=%zu/%zu position=(%d,%d) heading=%d\n",
            result, result == MISSION_COMPLETE, mission.dfs.status,
            mission.dfs.moves, mission_bfs_moves(&mission), mission_total_moves(&mission),
            mission.dfs.turns, mission_bfs_turns(&mission), mission_total_turns(&mission),
            mission_collected_packages(&mission), mission.dfs.package_count,
            mission.maze.mouse.x, mission.maze.mouse.y, mission.maze.heading);
    return result == MISSION_COMPLETE ? 0 : 1;
}
