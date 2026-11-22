#ifndef MICROMOUSE_MAZE_DFS_H
#define MICROMOUSE_MAZE_DFS_H

#include "maze.h"

#define MAZE_DFS_CAPACITY (MAZE_SIZE * MAZE_SIZE)

typedef enum {
    MAZE_DFS_RUNNING = 0,
    MAZE_DFS_READY_FOR_BFS,
    MAZE_DFS_EXPLORED_ALL,
    MAZE_DFS_ACTION_FAILED,
    MAZE_DFS_INVALID_STATE,
    MAZE_DFS_MOVE_LIMIT,
    MAZE_DFS_LOCAL_EXHAUSTED
} MazeDfsStatus;

/* The stack is the active physical DFS path, not another robot position. */
typedef struct {
    Position items[MAZE_DFS_CAPACITY];
    size_t size;
} MazeDfsStack;

bool maze_dfs_stack_push(MazeDfsStack *stack, Position position);
bool maze_dfs_stack_pop(MazeDfsStack *stack, Position *out);
bool maze_dfs_stack_peek(const MazeDfsStack *stack, Position *out);
bool maze_dfs_stack_is_empty(const MazeDfsStack *stack);

typedef struct {
    Maze *maze; /* The only authoritative map, pose, and visited array. */
    MazeDfsStack path;
    Position packages[MAZE_DFS_CAPACITY];
    size_t package_count;
    size_t next_package;
    size_t max_moves;
    size_t moves; /* Acknowledged forward actions during DFS. */
    size_t turns; /* Acknowledged 90-degree turns during DFS. */
    MazeDfsStatus status;
} MazeDfs;

bool maze_dfs_init(MazeDfs *dfs, Maze *maze,
                   const Position *packages, size_t count);
MazeDfsStatus maze_dfs_step(MazeDfs *dfs);
bool maze_dfs_drop_discovered(const MazeDfs *dfs);

#endif
