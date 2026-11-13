#include "Dfs.h"

#include <string.h>

static const int DX[4] = { 0, 1, 0, -1 };
static const int DY[4] = { 1, 0, -1, 0 };

static bool inside(int x, int y) {
    return x >= 0 && x < DFS_WIDTH && y >= 0 && y < DFS_HEIGHT;
}

static DfsDirection opposite(DfsDirection direction) {
    return (DfsDirection)((direction + 2) % 4);
}

bool dfs_stack_push(DfsStack *stack, DfsPoint point) {
    if (!stack || stack->size >= DFS_CELLS) return false;
    stack->items[stack->size++] = point;
    return true;
}

bool dfs_stack_pop(DfsStack *stack, DfsPoint *out) {
    if (!stack || !out || stack->size == 0) return false;
    *out = stack->items[--stack->size];
    return true;
}

bool dfs_stack_peek(const DfsStack *stack, DfsPoint *out) {
    if (!stack || !out || stack->size == 0) return false;
    *out = stack->items[stack->size - 1];
    return true;
}

bool dfs_stack_is_empty(const DfsStack *stack) {
    return !stack || stack->size == 0;
}

static void set_edge(DfsState *state, int x, int y, DfsDirection direction, DfsEdge edge) {
    int nx = x + DX[direction], ny = y + DY[direction];
    if (!inside(nx, ny)) edge = DFS_WALL;
    DfsCell *cell = &state->cells[x][y];
    DfsEdge previous = cell->edge[direction];
    cell->edge[direction] = edge;
    if (inside(nx, ny)) state->cells[nx][ny].edge[opposite(direction)] = edge;
    if (edge == DFS_WALL && previous != DFS_WALL && state->ops.set_wall)
        state->ops.set_wall(state->ops.context, x, y, direction);
}

static void sense(DfsState *state) {
    int x = state->position.x, y = state->position.y;
    DfsDirection dir = state->direction;
    set_edge(state, x, y, dir,
             state->ops.wall_front(state->ops.context) ? DFS_WALL : DFS_OPEN);
    set_edge(state, x, y, (DfsDirection)((dir + 3) % 4),
             state->ops.wall_left(state->ops.context) ? DFS_WALL : DFS_OPEN);
    set_edge(state, x, y, (DfsDirection)((dir + 1) % 4),
             state->ops.wall_right(state->ops.context) ? DFS_WALL : DFS_OPEN);
}

static void face(DfsState *state, DfsDirection target) {
    int turns = (target - state->direction + 4) % 4;
    if (turns == 1) state->ops.turn_right(state->ops.context);
    else if (turns == 3) state->ops.turn_left(state->ops.context);
    else if (turns == 2) {
        state->ops.turn_right(state->ops.context);
        state->ops.turn_right(state->ops.context);
    }
    state->direction = target;
}

/* A stack operation never moves the physical mouse. Move and verify first. */
static bool move_to(DfsState *state, DfsDirection direction) {
    int x = state->position.x, y = state->position.y;
    int nx = x + DX[direction], ny = y + DY[direction];
    if (!inside(nx, ny) || state->cells[x][y].edge[direction] != DFS_OPEN) return false;
    face(state, direction);
    if (state->ops.wall_front(state->ops.context) ||
        !state->ops.move_forward(state->ops.context)) {
        set_edge(state, x, y, direction, DFS_WALL);
        state->status = DFS_MOVE_FAILED;
        return false;
    }
    set_edge(state, x, y, direction, DFS_OPEN);
    state->position = (DfsPoint){ nx, ny };
    return true;
}

bool dfs_init(DfsState *state, DfsOps ops, const DfsPoint *packages, size_t count) {
    if (!state || count > DFS_CELLS || (count && !packages) ||
        !ops.wall_front || !ops.wall_left || !ops.wall_right ||
        !ops.move_forward || !ops.turn_left || !ops.turn_right) return false;
    for (size_t i = 0; i < count; ++i)
        if (!inside(packages[i].x, packages[i].y)) return false;
    memset(state, 0, sizeof(*state));
    state->ops = ops;
    state->direction = DFS_NORTH;
    state->status = DFS_RUNNING;
    state->package_count = count;
    if (count) memcpy(state->packages, packages, count * sizeof(*packages));
    for (int x = 0; x < DFS_WIDTH; ++x)
        for (int y = 0; y < DFS_HEIGHT; ++y) {
            if (y == DFS_HEIGHT - 1) state->cells[x][y].edge[DFS_NORTH] = DFS_WALL;
            if (x == DFS_WIDTH - 1) state->cells[x][y].edge[DFS_EAST] = DFS_WALL;
            if (y == 0) state->cells[x][y].edge[DFS_SOUTH] = DFS_WALL;
            if (x == 0) state->cells[x][y].edge[DFS_WEST] = DFS_WALL;
        }
    return dfs_stack_push(&state->path, state->position);
}

DfsStatus dfs_step(DfsState *state) {
    if (!state) return DFS_INVALID_INPUT;
    if (state->status != DFS_RUNNING) return state->status;
    int x = state->position.x, y = state->position.y;
    sense(state);
    if (!state->cells[x][y].visited) {
        state->cells[x][y].visited = true;
        if (state->ops.set_color) state->ops.set_color(state->ops.context, x, y, 'G');
    }
    if (x == DFS_WIDTH - 1 && y == DFS_HEIGHT - 1) state->drop_discovered = true;
    while (state->next_package < state->package_count &&
           state->packages[state->next_package].x == x &&
           state->packages[state->next_package].y == y)
        ++state->next_package;
    if (state->next_package == state->package_count && state->drop_discovered)
        return state->status = DFS_READY_FOR_BFS;

    for (int d = 0; d < 4; ++d) {
        int nx = x + DX[d], ny = y + DY[d];
        if (inside(nx, ny) && state->cells[x][y].edge[d] == DFS_OPEN &&
            !state->cells[nx][ny].visited) {
            if (!move_to(state, (DfsDirection)d)) return state->status;
            if (!dfs_stack_push(&state->path, state->position))
                return state->status = DFS_INVALID_INPUT;
            return state->status;
        }
    }
    if (state->path.size == 1) return state->status = DFS_EXPLORED_ALL;
    DfsPoint parent = state->path.items[state->path.size - 2];
    DfsDirection back = DFS_NORTH;
    bool found_parent = false;
    for (int d = 0; d < 4; ++d)
        if (x + DX[d] == parent.x && y + DY[d] == parent.y) {
            back = (DfsDirection)d;
            found_parent = true;
            break;
        }
    if (!found_parent) return state->status = DFS_INVALID_INPUT;
    if (!move_to(state, back)) return state->status;
    DfsPoint removed;
    if (!dfs_stack_pop(&state->path, &removed))
        return state->status = DFS_INVALID_INPUT;
    return state->status;
}
