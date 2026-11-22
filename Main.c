#include "Mission.h"
#include "PackageInput.h"

#include <stdio.h>

int main(int argc, char **argv) {
    PackageInput input;
    if (!package_input_parse(argc, argv, &input)) return 2;
    package_input_print(&input, stderr);
    if (input.check_only) return 0;

    MissionState mission;
    if (!mission_init(&mission, input.packages, input.package_count, input.max_moves))
        return 2;
    MissionStatus result = mission_run(&mission);
    fprintf(stderr,
            "Mission status=%d complete=%d DFS status=%d "
            "DFS moves=%zu BFS moves=%zu total moves=%zu "
            "DFS turns=%zu BFS turns=%zu total turns=%zu "
            "packages=%zu/%zu position=(%d,%d) heading=%d\n",
            result, result == MISSION_COMPLETE, mission.dfs.status,
            mission.dynamic_mode ? mission.dynamic_dfs_moves : mission.dfs.moves,
            mission_bfs_moves(&mission), mission_total_moves(&mission),
            mission.dynamic_mode ? mission.dynamic_dfs_turns : mission.dfs.turns,
            mission_bfs_turns(&mission), mission_total_turns(&mission),
            mission_collected_packages(&mission), mission.dfs.package_count,
            mission.maze.mouse.x, mission.maze.mouse.y, mission.maze.heading);
    return result == MISSION_COMPLETE ? 0 : 1;
}
