#include "MazeDfs.h"
#include "mms.h"

#include <stdlib.h>
#include <string.h>

/* These definitions affect only the choice among already known OPEN neighbors. */
#ifndef MAZE_DFS_STRATEGY
#define MAZE_DFS_STRATEGY 0
#endif
#if MAZE_DFS_STRATEGY < 0 || MAZE_DFS_STRATEGY > 1
#error Invalid MAZE_DFS_STRATEGY
#endif

#if MAZE_DFS_STRATEGY != 0
static Position choose_neighbor(const MazeDfs *dfs, const Position neighbors[4],
                                size_t count) {
    Position original = neighbors[0];
    if (count < 2) return original;
    Position target = dfs->next_package < dfs->package_count
        ? dfs->packages[dfs->next_package]
        : (Position){MAZE_SIZE - 1, MAZE_SIZE - 1};
    Position best_choice = original;
    int best = abs(original.x - target.x) + abs(original.y - target.y);
    for (size_t i = 1; i < count; ++i) {
        int distance = abs(neighbors[i].x - target.x) +
                       abs(neighbors[i].y - target.y);
        if (distance < best) {
            best = distance;
            best_choice = neighbors[i];
        }
    }
    return best_choice;
}
#endif

bool maze_dfs_stack_push(MazeDfsStack *stack, Position position) {
    if (stack == NULL || stack->size >= MAZE_DFS_CAPACITY) return false;
    stack->items[stack->size++] = position;
    return true;
}

bool maze_dfs_stack_pop(MazeDfsStack *stack, Position *out) {
    if (stack == NULL || out == NULL || stack->size == 0) return false;
    *out = stack->items[--stack->size];
    return true;
}

bool maze_dfs_stack_peek(const MazeDfsStack *stack, Position *out) {
    if (stack == NULL || out == NULL || stack->size == 0) return false;
    *out = stack->items[stack->size - 1];
    return true;
}

bool maze_dfs_stack_is_empty(const MazeDfsStack *stack) {
    return stack == NULL || stack->size == 0;
}

static bool same(Position a, Position b) {
    return a.x == b.x && a.y == b.y;
}

bool maze_dfs_init(MazeDfs *dfs, Maze *maze,
                   const Position *packages, size_t count) {
    if (dfs == NULL || maze == NULL || count > MAZE_DFS_CAPACITY ||
        (count != 0 && packages == NULL) ||
        !same(maze->mouse, (Position){0, 0}) || maze->heading != NORTH ||
        !maze_cell(maze, 0, 0)->visited) return false;
    for (size_t i = 0; i < count; ++i)
        if (!maze_in_bounds(packages[i].x, packages[i].y)) return false;
    memset(dfs, 0, sizeof(*dfs));
    dfs->maze = maze;
    dfs->package_count = count;
    dfs->max_moves = (size_t)-1;
    dfs->status = MAZE_DFS_RUNNING;
    if (count != 0) memcpy(dfs->packages, packages, count * sizeof(*packages));
    return maze_dfs_stack_push(&dfs->path, maze->mouse);
}

bool maze_dfs_drop_discovered(const MazeDfs *dfs) {
    if (dfs == NULL || dfs->maze == NULL) return false;
    const Cell *drop = maze_cell(dfs->maze, MAZE_SIZE - 1, MAZE_SIZE - 1);
    return drop != NULL && drop->visited;
}

static bool direction_to(Position from, Position to, Direction *out) {
    if (out == NULL) return false;
    for (int d = NORTH; d <= WEST; ++d) {
        Position next;
        if (maze_neighbor(from.x, from.y, (Direction)d, &next) && same(next, to)) {
            *out = (Direction)d;
            return true;
        }
    }
    return false;
}

static bool turn_right(MazeDfs *dfs) {
    if (!mms_turn_right(dfs->maze)) return false;
    ++dfs->turns;
    return true;
}

static bool turn_left(MazeDfs *dfs) {
    if (!mms_turn_left(dfs->maze)) return false;
    ++dfs->turns;
    return true;
}

static bool face(MazeDfs *dfs, Direction target) {
    Maze *maze = dfs->maze;
    int turns = (target - maze->heading + 4) % 4;
    if (turns == 1) return turn_right(dfs);
    if (turns == 3) return turn_left(dfs);
    if (turns == 2) return turn_right(dfs) && turn_right(dfs);
    return true;
}

static bool move_to(MazeDfs *dfs, Position target) {
    Maze *maze = dfs->maze;
    Direction target_direction;
    if (!direction_to(maze->mouse, target, &target_direction) ||
        !maze_can_move(maze, maze->mouse.x, maze->mouse.y, target_direction) ||
        !face(dfs, target_direction)) return false;
    /* Recheck the new front before moving; mms_forward validates the known edge. */
    if (!mms_sense(maze) ||
        !maze_can_move(maze, maze->mouse.x, maze->mouse.y, maze->heading) ||
        !mms_forward(maze)) return false;
    ++dfs->moves;
    return same(maze->mouse, target);
}

MazeDfsStatus maze_dfs_step(MazeDfs *dfs) {
    if (dfs == NULL || dfs->maze == NULL) return MAZE_DFS_INVALID_STATE;
    if (dfs->status != MAZE_DFS_RUNNING) return dfs->status;
    Maze *maze = dfs->maze;
    Position current = maze->mouse;
    Position top;
    if (!maze_dfs_stack_peek(&dfs->path, &top) || !same(top, current) ||
        !mms_sense(maze)) return dfs->status = MAZE_DFS_ACTION_FAILED;

    while (dfs->next_package < dfs->package_count &&
           same(current, dfs->packages[dfs->next_package]))
        ++dfs->next_package;
    if (dfs->next_package == dfs->package_count && maze_dfs_drop_discovered(dfs))
        return dfs->status = MAZE_DFS_READY_FOR_BFS;

    Position neighbors[4];
    size_t count = maze_neighbors(maze, current.x, current.y, true, neighbors);
    if (count > 0) {
        if (dfs->moves >= dfs->max_moves)
            return dfs->status = MAZE_DFS_MOVE_LIMIT;
        if (dfs->path.size >= MAZE_DFS_CAPACITY)
            return dfs->status = MAZE_DFS_INVALID_STATE;
        Position next = neighbors[0]; /* Member 1 orders N, E, S, W. */
#if MAZE_DFS_STRATEGY != 0
        next = choose_neighbor(dfs, neighbors, count);
#endif
        if (!move_to(dfs, next)) return dfs->status = MAZE_DFS_ACTION_FAILED;
        if (!maze_dfs_stack_push(&dfs->path, next))
            return dfs->status = MAZE_DFS_INVALID_STATE;
        return dfs->status;
    }

    if (dfs->path.size == 1) {
#if defined(MISSION_DYNAMIC) && MISSION_DYNAMIC
        return dfs->status = MAZE_DFS_LOCAL_EXHAUSTED;
#else
        return dfs->status = MAZE_DFS_EXPLORED_ALL;
#endif
    }
    if (dfs->moves >= dfs->max_moves)
        return dfs->status = MAZE_DFS_MOVE_LIMIT;
    Position parent = dfs->path.items[dfs->path.size - 2];
    if (!move_to(dfs, parent)) return dfs->status = MAZE_DFS_ACTION_FAILED;
    Position removed;
    if (!maze_dfs_stack_pop(&dfs->path, &removed) || !same(removed, current))
        return dfs->status = MAZE_DFS_INVALID_STATE;
    return dfs->status;
}
