#include "Mission.h"
#include "task1/mms.h"

#include <string.h>

bool mission_init(MissionState *state, const Position *packages,
                  size_t package_count, size_t max_moves) {
    if (state == NULL) return false;
    memset(state, 0, sizeof(*state));
    maze_init(&state->maze);
    if (!maze_dfs_init(&state->dfs, &state->maze, packages, package_count))
        return false;
    state->dfs.max_moves = max_moves;
    state->status = MISSION_READY;
    return true;
}

MissionStatus mission_run(MissionState *state) {
    if (state == NULL) return MISSION_SETUP_FAILED;
    if (state->status != MISSION_READY) return state->status;
    if (!mms_check_dimensions() || !mms_sense(&state->maze))
        return state->status = MISSION_SETUP_FAILED;

    while (maze_dfs_step(&state->dfs) == MAZE_DFS_RUNNING) { }
    if (state->dfs.status == MAZE_DFS_MOVE_LIMIT)
        return state->status = MISSION_MOVE_LIMIT;
    if (state->dfs.status != MAZE_DFS_READY_FOR_BFS &&
        state->dfs.status != MAZE_DFS_EXPLORED_ALL)
        return state->status = MISSION_DFS_FAILED;

    state->delivery = (Task3Mission){
        .packages = state->dfs.packages,
        .package_count = state->dfs.package_count,
        .next_package = state->dfs.next_package,
        .drop_off = {MAZE_SIZE - 1, MAZE_SIZE - 1},
        .max_moves = state->dfs.max_moves,
        .moves = state->dfs.moves,
        .turns = state->dfs.turns
    };
    state->delivery_started = true;
    bool delivered = task3_complete_delivery(&state->maze, &state->delivery);
    if (!delivered) {
        if (state->delivery.moves >= state->delivery.max_moves)
            return state->status = MISSION_MOVE_LIMIT;
        return state->status = MISSION_BFS_FAILED;
    }
    if (state->delivery.next_package != state->delivery.package_count ||
        state->maze.mouse.x != state->delivery.drop_off.x ||
        state->maze.mouse.y != state->delivery.drop_off.y)
        return state->status = MISSION_BFS_FAILED;
    return state->status = MISSION_COMPLETE;
}

size_t mission_total_moves(const MissionState *state) {
    if (state == NULL) return 0;
    return state->delivery_started ? state->delivery.moves : state->dfs.moves;
}

size_t mission_total_turns(const MissionState *state) {
    if (state == NULL) return 0;
    return state->delivery_started ? state->delivery.turns : state->dfs.turns;
}

size_t mission_bfs_moves(const MissionState *state) {
    if (state == NULL || !state->delivery_started) return 0;
    return state->delivery.moves - state->dfs.moves;
}

size_t mission_bfs_turns(const MissionState *state) {
    if (state == NULL || !state->delivery_started) return 0;
    return state->delivery.turns - state->dfs.turns;
}

size_t mission_collected_packages(const MissionState *state) {
    if (state == NULL) return 0;
    return state->delivery_started ? state->delivery.next_package : state->dfs.next_package;
}
