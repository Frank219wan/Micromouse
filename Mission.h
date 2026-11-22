#ifndef MICROMOUSE_MISSION_H
#define MICROMOUSE_MISSION_H

#include "MazeDfs.h"
#include "task3_bfs.h"

typedef enum {
    MISSION_READY = 0,
    MISSION_COMPLETE,
    MISSION_SETUP_FAILED,
    MISSION_DFS_FAILED,
    MISSION_MOVE_LIMIT,
    MISSION_BFS_FAILED
} MissionStatus;

typedef struct {
    Maze maze;             /* The only map and robot pose for the entire run. */
    MazeDfs dfs;
    Task3Mission delivery; /* Initialized from DFS only at handoff. */
    bool delivery_started;
    bool dynamic_mode;
    size_t dynamic_dfs_moves;
    size_t dynamic_dfs_turns;
    size_t dynamic_bfs_moves;
    size_t dynamic_bfs_turns;
    size_t dynamic_bfs_routes;
    size_t dynamic_dfs_restarts;
    Task3Status last_bfs_status; /* Preserves the precise Task 3 failure cause. */
    MissionStatus status;
} MissionState;

bool mission_init(MissionState *state, const Position *packages,
                  size_t package_count, size_t max_moves);
MissionStatus mission_run(MissionState *state);
size_t mission_total_moves(const MissionState *state);
size_t mission_total_turns(const MissionState *state);
size_t mission_bfs_moves(const MissionState *state);
size_t mission_bfs_turns(const MissionState *state);
size_t mission_collected_packages(const MissionState *state);

#endif
