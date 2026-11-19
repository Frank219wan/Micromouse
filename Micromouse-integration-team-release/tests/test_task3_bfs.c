#include "task3_bfs.h"
#include "mms.h"

#include <stdio.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "%s:%d: failed: %s\n", __FILE__, __LINE__, #expr); \
    return false; } } while (0)

static bool fail_turn;
static bool fail_move;

bool mms_turn_left(Maze *maze) {
    if (fail_turn) { fail_turn = false; return false; }
    maze_record_left_turn(maze);
    return true;
}
bool mms_turn_right(Maze *maze) {
    if (fail_turn) { fail_turn = false; return false; }
    maze_record_right_turn(maze);
    return true;
}
bool mms_forward(Maze *maze) {
    if (fail_move) { fail_move = false; return false; }
    return maze_record_forward(maze);
}
bool mms_sense(Maze *maze) { return maze != NULL; }

static bool open_edge(Maze *maze, int x, int y, Direction direction) {
    return maze_update_edge(maze, x, y, direction, OPEN);
}
static bool same(Position a, Position b) {
    return a.x == b.x && a.y == b.y;
}
static Task3Mission empty_mission(void) {
    Task3Mission mission = {0};
    mission.drop_off = (Position){15, 15};
    mission.max_moves = 1000;
    return mission;
}

static bool test_start_equals_target(void) {
    Maze maze; size_t length = 99;
    maze_init(&maze);
    CHECK(task3_find_path(&maze, (Position){0, 0}, (Position){0, 0},
                          NULL, 0, &length));
    CHECK(length == 0);
    return true;
}

static bool test_corridor(void) {
    Maze maze; Position path[2]; size_t length;
    maze_init(&maze);
    CHECK(open_edge(&maze, 0, 0, NORTH));
    CHECK(open_edge(&maze, 0, 1, NORTH));
    CHECK(task3_find_path(&maze, (Position){0, 0}, (Position){0, 2},
                          path, 2, &length));
    CHECK(length == 2 && same(path[0], (Position){0, 1}));
    CHECK(same(path[1], (Position){0, 2}));
    return true;
}

static bool test_shortest_branch(void) {
    Maze maze; Position path[8]; size_t length;
    maze_init(&maze);
    CHECK(open_edge(&maze, 0, 0, EAST));
    CHECK(open_edge(&maze, 1, 0, EAST));
    CHECK(open_edge(&maze, 0, 0, NORTH));
    CHECK(open_edge(&maze, 0, 1, EAST));
    CHECK(open_edge(&maze, 1, 1, EAST));
    CHECK(open_edge(&maze, 2, 1, SOUTH));
    CHECK(task3_find_path(&maze, (Position){0, 0}, (Position){2, 0},
                          path, 8, &length));
    CHECK(length == 2 && same(path[0], (Position){1, 0}));
    CHECK(same(path[1], (Position){2, 0}));
    return true;
}

static bool test_equal_routes_and_loop(void) {
    Maze maze; Position path[4]; size_t length;
    maze_init(&maze);
    CHECK(open_edge(&maze, 0, 0, NORTH));
    CHECK(open_edge(&maze, 0, 0, EAST));
    CHECK(open_edge(&maze, 0, 1, EAST));
    CHECK(open_edge(&maze, 1, 0, NORTH));
    CHECK(task3_find_path(&maze, (Position){0, 0}, (Position){1, 1},
                          path, 4, &length));
    CHECK(length == 2 && same(path[0], (Position){0, 1}));
    CHECK(same(path[1], (Position){1, 1}));
    return true;
}

static bool test_unreachable_and_unknown(void) {
    Maze maze; Position path[4]; size_t length = 99;
    maze_init(&maze);
    CHECK(!task3_find_path(&maze, (Position){0, 0}, (Position){0, 1},
                           path, 4, &length));
    CHECK(length == 0 && maze.cells[0][0].wall[NORTH] == UNKNOWN);
    CHECK(open_edge(&maze, 0, 0, EAST));
    CHECK(!task3_find_path(&maze, (Position){0, 0}, (Position){0, 1},
                           path, 4, &length));
    return true;
}

static bool test_visited_unchanged(void) {
    Maze maze; Position path[2]; size_t length;
    maze_init(&maze);
    CHECK(open_edge(&maze, 0, 0, EAST));
    CHECK(task3_find_path(&maze, (Position){0, 0}, (Position){1, 0},
                          path, 2, &length));
    CHECK(maze.cells[0][0].visited && !maze.cells[0][1].visited);
    return true;
}

static bool test_full_queue_and_path_capacity(void) {
    Maze maze; Position path[MAZE_SIZE * MAZE_SIZE]; size_t length;
    maze_init(&maze);
    for (int y = 0; y < MAZE_SIZE; ++y) {
        for (int x = 0; x < MAZE_SIZE - 1; ++x)
            CHECK(open_edge(&maze, x, y, EAST));
        if (y < MAZE_SIZE - 1)
            CHECK(open_edge(&maze, y % 2 == 0 ? 15 : 0, y, NORTH));
    }
    CHECK(!task3_find_path(&maze, (Position){0, 0}, (Position){0, 15},
                           path, 254, &length));
    CHECK(length == 0);
    CHECK(task3_find_path(&maze, (Position){0, 0}, (Position){0, 15},
                          path, 255, &length));
    CHECK(length == 255 && same(path[254], (Position){0, 15}));
    return true;
}

static bool test_bounds(void) {
    Maze maze; Position path[1]; size_t length;
    maze_init(&maze);
    CHECK(!task3_find_path(&maze, (Position){-1, 0}, (Position){0, 0},
                           path, 1, &length));
    CHECK(!task3_find_path(&maze, (Position){0, 0}, (Position){16, 0},
                           path, 1, &length));
    CHECK(!task3_find_path(&maze, (Position){0, 0}, (Position){0, 1},
                           NULL, 1, &length));
    return true;
}

static bool test_turn_and_move_failures(void) {
    Maze maze; Task3Mission mission;
    maze_init(&maze); CHECK(open_edge(&maze, 0, 0, EAST));
    mission = empty_mission(); fail_turn = true;
    CHECK(!task3_go_to(&maze, &mission, (Position){1, 0}));
    CHECK(maze.mouse.x == 0 && maze.heading == NORTH);
    CHECK(mission.moves == 0 && mission.turns == 0);
    mission = empty_mission(); fail_move = true;
    CHECK(!task3_go_to(&maze, &mission, (Position){1, 0}));
    CHECK(maze.mouse.x == 0 && maze.heading == EAST);
    CHECK(mission.moves == 0 && mission.turns == 1);
    return true;
}

static bool test_move_limit(void) {
    Maze maze; Task3Mission mission;
    maze_init(&maze); CHECK(open_edge(&maze, 0, 0, NORTH));
    mission = empty_mission(); mission.max_moves = 0;
    CHECK(!task3_go_to(&maze, &mission, (Position){0, 1}));
    CHECK(maze.mouse.y == 0 && mission.moves == 0 && mission.turns == 0);
    return true;
}

int main(void) {
    struct { const char *name; bool (*run)(void); } tests[] = {
        {"start equals target", test_start_equals_target},
        {"single corridor", test_corridor},
        {"shortest branch", test_shortest_branch},
        {"equal routes and loop", test_equal_routes_and_loop},
        {"unreachable and unknown walls", test_unreachable_and_unknown},
        {"visited unchanged", test_visited_unchanged},
        {"full queue and path capacity", test_full_queue_and_path_capacity},
        {"out-of-bounds coordinates", test_bounds},
        {"turn and move failures", test_turn_and_move_failures},
        {"move limit", test_move_limit}
    };
    int failures = 0;
    for (size_t i = 0; i < sizeof(tests) / sizeof(tests[0]); ++i) {
        bool passed = tests[i].run();
        printf("%s: %s\n", passed ? "PASS" : "FAIL", tests[i].name);
        failures += !passed;
    }
    printf("%zu BFS tests, %d failures\n", sizeof(tests) / sizeof(tests[0]), failures);
    return failures ? 1 : 0;
}
