#ifndef MICROMOUSE_DFS_H
#define MICROMOUSE_DFS_H

#include <stdbool.h>
#include <stddef.h>

#define DFS_WIDTH 16
#define DFS_HEIGHT 16
#define DFS_CELLS (DFS_WIDTH * DFS_HEIGHT)

typedef enum { DFS_NORTH = 0, DFS_EAST = 1, DFS_SOUTH = 2, DFS_WEST = 3 } DfsDirection;
typedef enum { DFS_UNKNOWN = 0, DFS_OPEN = 1, DFS_WALL = 2 } DfsEdge;
typedef enum {
    DFS_RUNNING = 0,
    DFS_READY_FOR_BFS,
    DFS_EXPLORED_ALL,
    DFS_MOVE_FAILED,
    DFS_INVALID_INPUT
} DfsStatus;

typedef struct { int x, y; } DfsPoint;
typedef struct {
    DfsPoint items[DFS_CELLS];
    size_t size;
} DfsStack;

bool dfs_stack_push(DfsStack *stack, DfsPoint point);
bool dfs_stack_pop(DfsStack *stack, DfsPoint *out);
bool dfs_stack_peek(const DfsStack *stack, DfsPoint *out);
bool dfs_stack_is_empty(const DfsStack *stack);

/* Interim 2D map contract. Member 1 should confirm or supply an adapter. */
typedef struct {
    DfsEdge edge[4];
    bool visited;
} DfsCell;

typedef struct {
    void *context;
    bool (*wall_front)(void *context);
    bool (*wall_left)(void *context);
    bool (*wall_right)(void *context);
    bool (*move_forward)(void *context);
    void (*turn_left)(void *context);
    void (*turn_right)(void *context);
    void (*set_wall)(void *context, int x, int y, DfsDirection direction);
    void (*set_color)(void *context, int x, int y, char color);
} DfsOps;

typedef struct {
    DfsCell cells[DFS_WIDTH][DFS_HEIGHT]; /* cells[x][y], origin at southwest */
    DfsPoint position;
    DfsDirection direction;
    DfsStack path;
    DfsPoint packages[DFS_CELLS];
    size_t package_count;
    size_t next_package;
    bool drop_discovered;
    DfsStatus status;
    DfsOps ops;
} DfsState;

bool dfs_init(DfsState *state, DfsOps ops, const DfsPoint *packages, size_t count);
DfsStatus dfs_step(DfsState *state);
/* State is the handoff snapshot: map, pose, visited, package progress and status. */

#endif
