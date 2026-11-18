#include "Dfs.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "%s:%d: assertion failed: %s\n", __FILE__, __LINE__, #expr); \
    return false; } } while (0)

typedef struct {
    bool walls[DFS_WIDTH][DFS_HEIGHT][4];
    DfsPoint position;
    DfsDirection direction;
    int moves, turns, attempts, wall_marks, color_marks;
    bool fail_next_move;
} Mock;

static const int DX[4] = { 0, 1, 0, -1 };
static const int DY[4] = { 1, 0, -1, 0 };

static void mock_init(Mock *mock) {
    memset(mock, 0, sizeof(*mock));
    for (int x = 0; x < DFS_WIDTH; ++x)
        for (int y = 0; y < DFS_HEIGHT; ++y)
            for (int d = 0; d < 4; ++d) mock->walls[x][y][d] = true;
}

static void open_edge(Mock *mock, int x, int y, DfsDirection d) {
    int nx = x + DX[d], ny = y + DY[d];
    if (nx < 0 || nx >= DFS_WIDTH || ny < 0 || ny >= DFS_HEIGHT) return;
    mock->walls[x][y][d] = false;
    mock->walls[nx][ny][(d + 2) % 4] = false;
}

static bool mock_wall(Mock *mock, int offset) {
    return mock->walls[mock->position.x][mock->position.y]
                      [(mock->direction + offset + 4) % 4];
}
static bool wall_front(void *ctx) { return mock_wall(ctx, 0); }
static bool wall_left(void *ctx) { return mock_wall(ctx, -1); }
static bool wall_right(void *ctx) { return mock_wall(ctx, 1); }
static bool move_forward(void *ctx) {
    Mock *mock = ctx;
    ++mock->attempts;
    if (mock->fail_next_move) { mock->fail_next_move = false; return false; }
    if (mock_wall(mock, 0)) return false;
    mock->position.x += DX[mock->direction];
    mock->position.y += DY[mock->direction];
    ++mock->moves;
    return true;
}
static void turn_left(void *ctx) {
    Mock *mock = ctx;
    mock->direction = (DfsDirection)((mock->direction + 3) % 4);
    ++mock->turns;
}
static void turn_right(void *ctx) {
    Mock *mock = ctx;
    mock->direction = (DfsDirection)((mock->direction + 1) % 4);
    ++mock->turns;
}
static void set_wall(void *ctx, int x, int y, DfsDirection d) {
    Mock *mock = ctx;
    (void)x; (void)y; (void)d;
    ++mock->wall_marks;
}
static void set_color(void *ctx, int x, int y, char c) {
    Mock *mock = ctx;
    (void)x; (void)y; (void)c;
    ++mock->color_marks;
}
static DfsOps ops(Mock *mock) {
    DfsOps result = { mock, wall_front, wall_left, wall_right, move_forward,
                      turn_left, turn_right, set_wall, set_color };
    return result;
}
static bool same_pose(const DfsState *state, const Mock *mock) {
    return state->position.x == mock->position.x &&
           state->position.y == mock->position.y && state->direction == mock->direction;
}
static bool run(DfsState *state, Mock *mock) {
    for (int i = 0; i < 600 && state->status == DFS_RUNNING; ++i) {
        dfs_step(state);
        if (!same_pose(state, mock)) return false;
    }
    return state->status != DFS_RUNNING;
}

static bool test_stack(void) {
    DfsStack stack = {0};
    DfsPoint point;
    CHECK(dfs_stack_is_empty(&stack));
    CHECK(!dfs_stack_pop(&stack, &point));
    CHECK(!dfs_stack_peek(&stack, &point));
    for (int i = 0; i < DFS_CELLS; ++i) CHECK(dfs_stack_push(&stack, (DfsPoint){i, 0}));
    CHECK(!dfs_stack_push(&stack, (DfsPoint){0, 0}));
    CHECK(dfs_stack_peek(&stack, &point) && point.x == DFS_CELLS - 1);
    for (int i = DFS_CELLS - 1; i >= 0; --i) {
        CHECK(dfs_stack_pop(&stack, &point));
        CHECK(point.x == i);
    }
    CHECK(dfs_stack_is_empty(&stack));
    return true;
}

static bool test_start(void) {
    Mock mock; DfsState state;
    mock_init(&mock);
    CHECK(dfs_init(&state, ops(&mock), NULL, 0));
    CHECK(state.position.x == 0 && state.position.y == 0);
    CHECK(state.direction == DFS_NORTH && state.path.size == 1);
    CHECK(state.cells[0][0].edge[DFS_NORTH] == DFS_UNKNOWN);
    CHECK(!state.cells[0][0].visited);
    return true;
}

static bool test_open_area(void) {
    Mock mock; DfsState state;
    mock_init(&mock);
    open_edge(&mock, 0, 0, DFS_NORTH); open_edge(&mock, 0, 0, DFS_EAST);
    open_edge(&mock, 0, 1, DFS_EAST); open_edge(&mock, 1, 0, DFS_NORTH);
    CHECK(dfs_init(&state, ops(&mock), NULL, 0));
    CHECK(run(&state, &mock));
    CHECK(state.status == DFS_EXPLORED_ALL && mock.color_marks == 4);
    CHECK(mock.moves == 6 && state.path.size == 1);
    CHECK(state.cells[1][1].visited);
    return true;
}

static bool test_corridor(void) {
    Mock mock; DfsState state;
    mock_init(&mock);
    open_edge(&mock, 0, 0, DFS_NORTH); open_edge(&mock, 0, 1, DFS_NORTH);
    CHECK(dfs_init(&state, ops(&mock), NULL, 0));
    CHECK(run(&state, &mock));
    CHECK(mock.color_marks == 3 && mock.moves == 4);
    CHECK(state.position.y == 0 && state.path.size == 1);
    return true;
}

static bool test_dead_end_backtrack(void) {
    Mock mock; DfsState state;
    mock_init(&mock); open_edge(&mock, 0, 0, DFS_NORTH);
    CHECK(dfs_init(&state, ops(&mock), NULL, 0));
    CHECK(dfs_step(&state) == DFS_RUNNING && state.position.y == 1);
    CHECK(dfs_step(&state) == DFS_RUNNING && state.position.y == 0);
    CHECK(mock.moves == 2 && mock.turns == 2);
    CHECK(state.direction == DFS_SOUTH && state.path.size == 1);
    CHECK(dfs_step(&state) == DFS_EXPLORED_ALL);
    return true;
}

static bool test_forks(void) {
    Mock mock; DfsState state;
    mock_init(&mock);
    open_edge(&mock, 0, 0, DFS_NORTH); open_edge(&mock, 0, 0, DFS_EAST);
    CHECK(dfs_init(&state, ops(&mock), NULL, 0));
    CHECK(run(&state, &mock));
    CHECK(state.status == DFS_EXPLORED_ALL && mock.color_marks == 3);
    CHECK(mock.moves == 4 && state.cells[1][0].visited);
    return true;
}

static bool test_loop(void) {
    Mock mock; DfsState state;
    mock_init(&mock);
    open_edge(&mock, 0, 0, DFS_NORTH); open_edge(&mock, 0, 1, DFS_EAST);
    open_edge(&mock, 1, 1, DFS_SOUTH); open_edge(&mock, 1, 0, DFS_WEST);
    CHECK(dfs_init(&state, ops(&mock), NULL, 0));
    CHECK(run(&state, &mock));
    CHECK(mock.color_marks == 4 && mock.moves == 6);
    return true;
}

static bool test_no_repeat_visits(void) {
    Mock mock; DfsState state;
    mock_init(&mock);
    open_edge(&mock, 0, 0, DFS_NORTH); open_edge(&mock, 0, 1, DFS_EAST);
    open_edge(&mock, 1, 1, DFS_SOUTH); open_edge(&mock, 1, 0, DFS_WEST);
    CHECK(dfs_init(&state, ops(&mock), NULL, 0));
    CHECK(run(&state, &mock));
    CHECK(mock.color_marks == 4);
    CHECK(mock.moves == 2 * (mock.color_marks - 1));
    return true;
}

static bool test_boundaries(void) {
    Mock mock; DfsState state;
    mock_init(&mock);
    CHECK(dfs_init(&state, ops(&mock), NULL, 0));
    CHECK(run(&state, &mock));
    CHECK(state.status == DFS_EXPLORED_ALL && mock.moves == 0);
    CHECK(state.cells[0][0].edge[DFS_WEST] == DFS_WALL);
    CHECK(state.cells[0][0].edge[DFS_SOUTH] == DFS_WALL);
    CHECK(state.cells[15][15].edge[DFS_NORTH] == DFS_WALL);
    CHECK(state.cells[15][15].edge[DFS_EAST] == DFS_WALL);
    return true;
}

static bool test_package_order(void) {
    Mock mock; DfsState state;
    DfsPoint packages[] = {{0, 1}, {0, 2}};
    mock_init(&mock);
    open_edge(&mock, 0, 0, DFS_NORTH); open_edge(&mock, 0, 1, DFS_NORTH);
    CHECK(dfs_init(&state, ops(&mock), packages, 2));
    CHECK(run(&state, &mock));
    CHECK(state.next_package == 2 && state.status == DFS_EXPLORED_ALL);
    return true;
}

static bool test_later_package_revisit(void) {
    Mock mock; DfsState state;
    DfsPoint packages[] = {{1, 1}, {0, 1}};
    mock_init(&mock);
    open_edge(&mock, 0, 0, DFS_NORTH); open_edge(&mock, 0, 1, DFS_EAST);
    CHECK(dfs_init(&state, ops(&mock), packages, 2));
    CHECK(dfs_step(&state) == DFS_RUNNING && state.position.x == 0 && state.position.y == 1);
    CHECK(dfs_step(&state) == DFS_RUNNING && state.position.x == 1 && state.next_package == 0);
    CHECK(dfs_step(&state) == DFS_RUNNING && state.position.x == 0 && state.next_package == 1);
    CHECK(dfs_step(&state) == DFS_RUNNING && state.position.y == 0 && state.next_package == 2);
    CHECK(mock.moves == 4); /* The later package was physically revisited. */
    CHECK(run(&state, &mock));
    return true;
}

static bool test_termination(void) {
    Mock mock; DfsState state;
    DfsPoint package = {0, 1};
    mock_init(&mock);
    for (int y = 0; y < 15; ++y) open_edge(&mock, 0, y, DFS_NORTH);
    for (int x = 0; x < 15; ++x) open_edge(&mock, x, 15, DFS_EAST);
    CHECK(dfs_init(&state, ops(&mock), &package, 1));
    CHECK(run(&state, &mock));
    CHECK(state.status == DFS_READY_FOR_BFS && state.drop_discovered);
    CHECK(state.next_package == 1 && state.position.x == 15 && state.position.y == 15);
    CHECK(state.path.size == 31 && mock.moves == 30);
    return true;
}

static bool test_move_failure(void) {
    Mock mock; DfsState state;
    mock_init(&mock); open_edge(&mock, 0, 0, DFS_NORTH);
    mock.fail_next_move = true;
    CHECK(dfs_init(&state, ops(&mock), NULL, 0));
    CHECK(dfs_step(&state) == DFS_MOVE_FAILED);
    CHECK(same_pose(&state, &mock));
    CHECK(state.position.y == 0 && state.path.size == 1);
    CHECK(state.cells[0][0].edge[DFS_NORTH] == DFS_WALL);
    CHECK(mock.attempts == 1 && mock.moves == 0);
    return true;
}

static bool test_backtrack_move_failure(void) {
    Mock mock; DfsState state;
    mock_init(&mock); open_edge(&mock, 0, 0, DFS_NORTH);
    CHECK(dfs_init(&state, ops(&mock), NULL, 0));
    CHECK(dfs_step(&state) == DFS_RUNNING && state.position.y == 1);
    mock.fail_next_move = true;
    CHECK(dfs_step(&state) == DFS_MOVE_FAILED);
    CHECK(same_pose(&state, &mock));
    CHECK(state.position.y == 1 && state.path.size == 2);
    CHECK(mock.moves == 1 && mock.attempts == 2);
    return true;
}

static bool test_deferred_package_handoff(void) {
    Mock mock; DfsState state;
    DfsPoint packages[] = {{1, 0}, {0, 1}};
    mock_init(&mock);
    open_edge(&mock, 0, 0, DFS_NORTH); open_edge(&mock, 0, 0, DFS_EAST);
    CHECK(dfs_init(&state, ops(&mock), packages, 2));
    CHECK(run(&state, &mock));
    CHECK(state.cells[0][1].visited && state.cells[1][0].visited);
    CHECK(state.status == DFS_EXPLORED_ALL && state.next_package == 1);
    CHECK(state.packages[state.next_package].x == 0);
    CHECK(state.packages[state.next_package].y == 1);
    return true;
}

int main(void) {
    struct { const char *name; bool (*fn)(void); } tests[] = {
        {"stack capacity and underflow", test_stack},
        {"start initialization", test_start},
        {"open area", test_open_area},
        {"single corridor", test_corridor},
        {"dead end and physical backtracking", test_dead_end_backtrack},
        {"multiple forks", test_forks},
        {"loop", test_loop},
        {"repeat visit control", test_no_repeat_visits},
        {"boundary handling", test_boundaries},
        {"ordered packages", test_package_order},
        {"later package revisit", test_later_package_revisit},
        {"DFS termination", test_termination},
        {"failed move keeps position", test_move_failure},
        {"failed backtrack keeps stack and position", test_backtrack_move_failure},
        {"deferred package for BFS handoff", test_deferred_package_handoff}
    };
    int failures = 0;
    for (size_t i = 0; i < sizeof(tests) / sizeof(tests[0]); ++i) {
        bool passed = tests[i].fn();
        printf("%s: %s\n", passed ? "PASS" : "FAIL", tests[i].name);
        if (!passed) ++failures;
    }
    printf("%zu tests, %d failures\n", sizeof(tests) / sizeof(tests[0]), failures);
    return failures ? 1 : 0;
}
