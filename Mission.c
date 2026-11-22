#include "Mission.h"
#include "mms.h"

#include <string.h>

#if defined(EXPERIMENT_DIAGNOSTICS) && EXPERIMENT_DIAGNOSTICS
extern void experiment_dfs_handoff(const MissionState *state);
#if defined(MISSION_DYNAMIC) && MISSION_DYNAMIC
extern void experiment_dynamic_checkpoint(const MissionState *state);
extern void experiment_dynamic_phase(int phase);
#endif
#endif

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

#if defined(MISSION_DYNAMIC) && MISSION_DYNAMIC
static bool same_position(Position a, Position b) {
    return a.x == b.x && a.y == b.y;
}

static void sync_to_bfs(MissionState *state) {
    state->delivery.next_package = state->dfs.next_package;
    state->delivery.moves = state->dfs.moves;
    state->delivery.turns = state->dfs.turns;
}

static bool sync_to_dfs(MissionState *state, bool reset_path) {
    state->dfs.next_package = state->delivery.next_package;
    state->dfs.moves = state->delivery.moves;
    state->dfs.turns = state->delivery.turns;
    /* BFS changed the physical pose. Discard the old active DFS path; a new
       DFS episode starts at the acknowledged position on the shared map. */
    if (reset_path) {
        ++state->dynamic_dfs_restarts;
        state->dfs.path.size = 0;
        if (!maze_dfs_stack_push(&state->dfs.path, state->maze.mouse))
            return false;
        state->dfs.status = MAZE_DFS_RUNNING;
    }
#if defined(EXPERIMENT_DIAGNOSTICS) && EXPERIMENT_DIAGNOSTICS
    experiment_dynamic_checkpoint(state);
#endif
    return true;
}

static bool nearest_frontier(const Maze *maze, Position *frontier) {
    Position path[MAZE_DFS_CAPACITY];
    size_t length, best = MAZE_DFS_CAPACITY + 1;
    bool found = false;
    for (int y = 0; y < MAZE_SIZE; ++y)
        for (int x = 0; x < MAZE_SIZE; ++x) {
            Position open[4];
            if (!maze->cells[y][x].visited ||
                maze_neighbors(maze, x, y, true, open) == 0 ||
                !task3_find_path(maze, maze->mouse, (Position){x, y},
                                 path, MAZE_DFS_CAPACITY, &length) ||
                length >= best) continue;
            best = length;
            *frontier = (Position){x, y};
            found = true;
        }
    return found;
}

static MissionStatus run_dynamic(MissionState *state) {
    if (!mms_check_dimensions() || !mms_sense(&state->maze))
        return state->status = MISSION_SETUP_FAILED;
    state->dynamic_mode = true;
    state->delivery = (Task3Mission){
        .packages = state->dfs.packages,
        .package_count = state->dfs.package_count,
        .drop_off = {MAZE_SIZE - 1, MAZE_SIZE - 1},
        .max_moves = state->dfs.max_moves
    };
    state->delivery_started = true;
#if defined(EXPERIMENT_DIAGNOSTICS) && EXPERIMENT_DIAGNOSTICS
    experiment_dfs_handoff(state);
#endif
    for (;;) {
        /* A DFS forward action marks arrival before the next DFS step senses
           it. Sense now so an immediate BFS switch cannot leave it unknown. */
        if (!mms_sense(&state->maze))
            return state->status = MISSION_DFS_FAILED;
        Position target = state->delivery.next_package < state->delivery.package_count
            ? state->delivery.packages[state->delivery.next_package]
            : state->delivery.drop_off;
        if (state->delivery.moves >= state->delivery.max_moves &&
            !same_position(state->maze.mouse, target))
            return state->status = MISSION_MOVE_LIMIT;
        Position path[MAZE_DFS_CAPACITY];
        size_t length = 0;
        Task3PathStatus path_status = task3_find_path_oriented(
            &state->maze, state->maze.mouse, state->maze.heading, target,
            path, MAZE_DFS_CAPACITY, &length);
        if (path_status != TASK3_PATH_FOUND &&
            path_status != TASK3_PATH_UNREACHABLE)
            return state->status = MISSION_BFS_FAILED;
        if (path_status == TASK3_PATH_FOUND) {
            if (length != 0) ++state->dynamic_bfs_routes;
            size_t before_moves = state->delivery.moves;
            size_t before_turns = state->delivery.turns;
#if defined(EXPERIMENT_DIAGNOSTICS) && EXPERIMENT_DIAGNOSTICS
            experiment_dynamic_phase(2);
#endif
            state->last_bfs_status =
                task3_go_to_status(&state->maze, &state->delivery, target);
            state->dynamic_bfs_moves += state->delivery.moves - before_moves;
            state->dynamic_bfs_turns += state->delivery.turns - before_turns;
            if (state->last_bfs_status == TASK3_MOVE_LIMIT_REACHED)
                return state->status = MISSION_MOVE_LIMIT;
            if (state->last_bfs_status != TASK3_REACHED &&
                state->last_bfs_status != TASK3_NO_KNOWN_ROUTE)
                return state->status = MISSION_BFS_FAILED;
            if (state->last_bfs_status == TASK3_REACHED) {
                if (state->delivery.next_package == state->delivery.package_count &&
                    same_position(state->maze.mouse, state->delivery.drop_off))
                    return state->status = MISSION_COMPLETE;
                if (!sync_to_dfs(state, length != 0))
                    return state->status = MISSION_DFS_FAILED;
                continue;
            }
            /* NO_KNOWN_ROUTE took no action; resume DFS below. */
        }
        if (!sync_to_dfs(state, false))
            return state->status = MISSION_DFS_FAILED;
        size_t before_moves = state->dfs.moves;
        size_t before_turns = state->dfs.turns;
#if defined(EXPERIMENT_DIAGNOSTICS) && EXPERIMENT_DIAGNOSTICS
        experiment_dynamic_phase(1);
#endif
        MazeDfsStatus result = maze_dfs_step(&state->dfs);
        state->dynamic_dfs_moves += state->dfs.moves - before_moves;
        state->dynamic_dfs_turns += state->dfs.turns - before_turns;
#if defined(EXPERIMENT_DIAGNOSTICS) && EXPERIMENT_DIAGNOSTICS
        if (result == MAZE_DFS_RUNNING || result == MAZE_DFS_LOCAL_EXHAUSTED)
            experiment_dynamic_checkpoint(state);
#endif
        sync_to_bfs(state);
        if (result == MAZE_DFS_RUNNING || result == MAZE_DFS_READY_FOR_BFS)
            continue;
        if (result == MAZE_DFS_MOVE_LIMIT)
            return state->status = MISSION_MOVE_LIMIT;
        if (result != MAZE_DFS_LOCAL_EXHAUSTED)
            return state->status = MISSION_DFS_FAILED;
        Position frontier;
        if (!nearest_frontier(&state->maze, &frontier)) {
            state->dfs.status = MAZE_DFS_EXPLORED_ALL;
            return state->status = MISSION_BFS_FAILED;
        }
        before_moves = state->delivery.moves;
        before_turns = state->delivery.turns;
        if (!same_position(state->maze.mouse, frontier)) ++state->dynamic_bfs_routes;
#if defined(EXPERIMENT_DIAGNOSTICS) && EXPERIMENT_DIAGNOSTICS
        experiment_dynamic_phase(2);
#endif
        state->last_bfs_status =
            task3_go_to_status(&state->maze, &state->delivery, frontier);
        state->dynamic_bfs_moves += state->delivery.moves - before_moves;
        state->dynamic_bfs_turns += state->delivery.turns - before_turns;
        if (state->last_bfs_status == TASK3_MOVE_LIMIT_REACHED)
            return state->status = MISSION_MOVE_LIMIT;
        if (state->last_bfs_status != TASK3_REACHED)
            return state->status = MISSION_BFS_FAILED;
        if (!sync_to_dfs(state, true))
            return state->status = MISSION_DFS_FAILED;
    }
}
#endif

MissionStatus mission_run(MissionState *state) {
    if (state == NULL) return MISSION_SETUP_FAILED;
    if (state->status != MISSION_READY) return state->status;
#if defined(MISSION_DYNAMIC) && MISSION_DYNAMIC
    return run_dynamic(state);
#endif
    if (!mms_check_dimensions() || !mms_sense(&state->maze))
        return state->status = MISSION_SETUP_FAILED;

    while (maze_dfs_step(&state->dfs) == MAZE_DFS_RUNNING) { }
    if (state->dfs.status == MAZE_DFS_MOVE_LIMIT)
        return state->status = MISSION_MOVE_LIMIT;
    if (state->dfs.status != MAZE_DFS_READY_FOR_BFS &&
        state->dfs.status != MAZE_DFS_EXPLORED_ALL)
        return state->status = MISSION_DFS_FAILED;

#if defined(EXPERIMENT_DIAGNOSTICS) && EXPERIMENT_DIAGNOSTICS
    experiment_dfs_handoff(state);
#endif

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
    if (state->dynamic_mode) return state->dynamic_bfs_moves;
    return state->delivery.moves - state->dfs.moves;
}

size_t mission_bfs_turns(const MissionState *state) {
    if (state == NULL || !state->delivery_started) return 0;
    if (state->dynamic_mode) return state->dynamic_bfs_turns;
    return state->delivery.turns - state->dfs.turns;
}

size_t mission_collected_packages(const MissionState *state) {
    if (state == NULL) return 0;
    return state->delivery_started ? state->delivery.next_package : state->dfs.next_package;
}
