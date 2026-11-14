#include "Mission.h"
#include "API.h"

#include <stdio.h>
#include <string.h>

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "%s:%d: failed: %s\n", __FILE__, __LINE__, #expr); \
    return false; } } while (0)

typedef struct {
    bool walls[MAZE_SIZE][MAZE_SIZE][4];
    Position mouse;
    Direction heading;
    size_t moves, turns, attempts;
    Position trace[1024];
    size_t trace_length;
    size_t fail_move_on_attempt;
    int fail_sensor_after_moves;
} World;

static World world;
static const int DX[4] = {0, 1, 0, -1};
static const int DY[4] = {1, 0, -1, 0};

static void reset_world(void) {
    memset(&world, 0, sizeof(world));
    world.fail_sensor_after_moves = -1;
    for (int y = 0; y < MAZE_SIZE; ++y)
        for (int x = 0; x < MAZE_SIZE; ++x)
            for (int d = 0; d < 4; ++d) world.walls[y][x][d] = true;
}

static void open_edge(int x, int y, Direction direction) {
    int nx = x + DX[direction], ny = y + DY[direction];
    if (!maze_in_bounds(nx, ny)) return;
    world.walls[y][x][direction] = false;
    world.walls[ny][nx][maze_opposite(direction)] = false;
}

static void make_l_corridor(void) {
    for (int y = 0; y < 15; ++y) open_edge(0, y, NORTH);
    for (int x = 0; x < 15; ++x) open_edge(x, 15, EAST);
}

static void make_deferred_package_maze(void) {
    open_edge(0, 0, NORTH); /* Later package on a dead-end branch. */
    for (int x = 0; x < 15; ++x) open_edge(x, 0, EAST);
    for (int y = 0; y < 15; ++y) open_edge(15, y, NORTH);
}

static void make_multi_package_maze(void) {
    for (int y = 0; y < 5; ++y) open_edge(0, y, NORTH);
    for (int x = 0; x < 15; ++x) open_edge(x, 0, EAST);
    for (int y = 0; y < 15; ++y) open_edge(15, y, NORTH);
}

static int sensed(int offset) {
    if (world.fail_sensor_after_moves >= 0 &&
        world.moves >= (size_t)world.fail_sensor_after_moves) return -1;
    Direction direction = (Direction)((world.heading + offset + 4) % 4);
    return world.walls[world.mouse.y][world.mouse.x][direction] ? 1 : 0;
}

/* This virtual API drives the real Task 1 MMS adapter and both algorithms. */
int API_mazeWidth(void) { return MAZE_SIZE; }
int API_mazeHeight(void) { return MAZE_SIZE; }
int API_wallFront(void) { return sensed(0); }
int API_wallLeft(void) { return sensed(-1); }
int API_wallRight(void) { return sensed(1); }
int API_moveForward(void) {
    ++world.attempts;
    if (world.attempts == world.fail_move_on_attempt || sensed(0) != 0 ||
        world.trace_length >= sizeof(world.trace) / sizeof(world.trace[0])) return 0;
    world.mouse.x += DX[world.heading];
    world.mouse.y += DY[world.heading];
    world.trace[world.trace_length++] = world.mouse;
    ++world.moves;
    return 1;
}
int API_turnLeft(void) {
    world.heading = maze_left(world.heading);
    ++world.turns;
    return 1;
}
int API_turnRight(void) {
    world.heading = maze_right(world.heading);
    ++world.turns;
    return 1;
}
int API_setWall(int x, int y, char d) {
    (void)x; (void)y;
    return strchr("nesw", d) != NULL;
}
int API_clearWall(int x, int y, char d) {
    (void)x; (void)y;
    return strchr("nesw", d) != NULL;
}
int API_setColor(int x, int y, char color) {
    (void)x; (void)y;
    return color == 'g';
}

static bool same_pose(const MissionState *state) {
    return state->maze.mouse.x == world.mouse.x &&
           state->maze.mouse.y == world.mouse.y &&
           state->maze.heading == world.heading;
}

static bool same_position(Position a, Position b) {
    return a.x == b.x && a.y == b.y;
}

static bool trace_turns(size_t split, size_t *dfs_turns, size_t *bfs_turns) {
    Position previous = {0, 0};
    Direction heading = NORTH;
    *dfs_turns = *bfs_turns = 0;
    for (size_t i = 0; i < world.trace_length; ++i) {
        Position next = world.trace[i];
        Direction desired;
        if (next.x == previous.x && next.y == previous.y + 1) desired = NORTH;
        else if (next.x == previous.x + 1 && next.y == previous.y) desired = EAST;
        else if (next.x == previous.x && next.y == previous.y - 1) desired = SOUTH;
        else if (next.x == previous.x - 1 && next.y == previous.y) desired = WEST;
        else return false;
        int difference = (desired - heading + 4) % 4;
        size_t turns = difference == 3 ? 1u : (size_t)difference;
        if (i < split) *dfs_turns += turns;
        else *bfs_turns += turns;
        heading = desired;
        previous = next;
    }
    return heading == world.heading;
}

static bool test_a_ordered_two_packages(void) {
    MissionState state;
    Position packages[] = {{0, 1}, {15, 15}};
    reset_world(); make_l_corridor();
    CHECK(mission_init(&state, packages, 2, 100));
    CHECK(mission_run(&state) == MISSION_COMPLETE);
    CHECK(state.dfs.status == MAZE_DFS_READY_FOR_BFS);
    CHECK(state.dfs.next_package == 2 && mission_collected_packages(&state) == 2);
    CHECK(state.dfs.moves == 30 && mission_bfs_moves(&state) == 0);
    CHECK(mission_total_moves(&state) == world.moves &&
          mission_total_turns(&state) == world.turns && same_pose(&state));
    return true;
}

static bool test_b_early_later_package_not_counted(void) {
    MissionState state;
    Position packages[] = {{1, 0}, {0, 1}};
    reset_world(); make_deferred_package_maze();
    CHECK(mission_init(&state, packages, 2, 200));
    CHECK(maze_dfs_step(&state.dfs) == MAZE_DFS_RUNNING);
    CHECK(same_position(state.maze.mouse, packages[1]));
    CHECK(state.maze.cells[1][0].visited && state.dfs.next_package == 0);
    CHECK(maze_dfs_step(&state.dfs) == MAZE_DFS_RUNNING);
    CHECK(same_position(state.maze.mouse, (Position){0, 0}));
    CHECK(state.dfs.next_package == 0 && state.dfs.moves == 2);
    CHECK(same_pose(&state));
    return true;
}

static bool test_c_bfs_resumes_missing_package(void) {
    MissionState state;
    Position packages[] = {{1, 0}, {0, 1}};
    reset_world(); make_deferred_package_maze();
    CHECK(mission_init(&state, packages, 2, 200));
    CHECK(mission_run(&state) == MISSION_COMPLETE);
    CHECK(state.dfs.status == MAZE_DFS_EXPLORED_ALL);
    CHECK(state.dfs.next_package == 1 && state.delivery.next_package == 2);
    CHECK(state.maze.cells[1][0].visited && state.maze.cells[0][1].visited);
    CHECK(state.maze.mouse.x == 15 && state.maze.mouse.y == 15);
    CHECK(state.dfs.moves == 62 && mission_bfs_moves(&state) == 32);
    CHECK(mission_total_moves(&state) == 94 && mission_total_moves(&state) == world.moves);
    CHECK(mission_total_turns(&state) == state.dfs.turns + mission_bfs_turns(&state));
    CHECK(mission_total_turns(&state) == world.turns && same_pose(&state));
    return true;
}

static bool test_e_all_collected_at_drop(void) {
    MissionState state;
    Position packages[] = {{0, 1}, {15, 15}};
    reset_world(); make_l_corridor();
    CHECK(mission_init(&state, packages, 2, 100));
    CHECK(mission_run(&state) == MISSION_COMPLETE);
    CHECK(mission_collected_packages(&state) == state.dfs.package_count);
    CHECK(same_position(state.maze.mouse, (Position){15, 15}));
    CHECK(state.delivery_started && state.status == MISSION_COMPLETE);
    CHECK(mission_total_moves(&state) == world.moves &&
          mission_total_turns(&state) == world.turns && same_pose(&state));
    return true;
}

static bool test_multi_package_count(size_t count, size_t expected_bfs_moves) {
    MissionState state;
    Position packages[10];
    size_t previous_collection = 0;
    size_t expected_dfs_turns, expected_bfs_turns;
    reset_world(); make_multi_package_maze();
    for (size_t i = 0; i < count; ++i) {
        packages[i] = i % 2 == 0
            ? (Position){(int)(i / 2 + 1), 0}
            : (Position){0, (int)(i / 2 + 1)};
    }
    CHECK(mission_init(&state, packages, count, 1024));
    CHECK(mission_run(&state) == MISSION_COMPLETE);
    CHECK(state.dfs.maze == &state.maze &&
          state.delivery.packages == state.dfs.packages);
    CHECK(state.dfs.status == MAZE_DFS_EXPLORED_ALL);
    CHECK(state.dfs.next_package == 1 && state.delivery.next_package == count);
    CHECK(mission_collected_packages(&state) == count);
    CHECK(state.dfs.moves == 70 && mission_bfs_moves(&state) == expected_bfs_moves);
    CHECK(mission_total_moves(&state) == 70 + expected_bfs_moves);
    CHECK(world.moves == world.trace_length && world.moves == mission_total_moves(&state));
    CHECK(same_position(state.maze.mouse, (Position){15, 15}) && same_pose(&state));
    for (size_t i = 0; i < count; ++i) {
        size_t first = world.trace_length;
        size_t due = world.trace_length;
        CHECK(state.maze.cells[packages[i].y][packages[i].x].visited);
        for (size_t j = 0; j < world.trace_length; ++j)
            if (same_position(world.trace[j], packages[i])) { first = j; break; }
        for (size_t j = i == 0 ? 0 : previous_collection + 1;
             j < world.trace_length; ++j)
            if (same_position(world.trace[j], packages[i])) { due = j; break; }
        CHECK(first < world.trace_length && due < world.trace_length);
        if (i == 0) CHECK(due < state.dfs.moves);
        else CHECK(first < due && due >= state.dfs.moves);
        previous_collection = due;
    }
    CHECK(trace_turns(state.dfs.moves, &expected_dfs_turns, &expected_bfs_turns));
    CHECK(state.dfs.turns == expected_dfs_turns);
    CHECK(mission_bfs_turns(&state) == expected_bfs_turns);
    CHECK(mission_total_turns(&state) == world.turns &&
          mission_total_turns(&state) == expected_dfs_turns + expected_bfs_turns);
    printf("packages=%zu DFS=%zu moves/%zu turns BFS=%zu moves/%zu turns "
           "total=%zu moves/%zu turns\n", count,
           state.dfs.moves, state.dfs.turns,
           mission_bfs_moves(&state), mission_bfs_turns(&state),
           mission_total_moves(&state), mission_total_turns(&state));
    return true;
}

static bool test_packages_2(void) { return test_multi_package_count(2, 32); }
static bool test_packages_4(void) { return test_multi_package_count(4, 40); }
static bool test_packages_6(void) { return test_multi_package_count(6, 52); }
static bool test_packages_8(void) { return test_multi_package_count(8, 68); }
static bool test_packages_10(void) { return test_multi_package_count(10, 88); }

static bool test_d_packages_complete_without_drop(void) {
    MissionState state;
    Position package = {0, 1};
    reset_world(); open_edge(0, 0, NORTH);
    CHECK(mission_init(&state, &package, 1, 20));
    CHECK(mission_run(&state) == MISSION_BFS_FAILED);
    CHECK(state.dfs.status == MAZE_DFS_EXPLORED_ALL);
    CHECK(state.dfs.next_package == 1 && !maze_dfs_drop_discovered(&state.dfs));
    CHECK(mission_collected_packages(&state) == 1 && world.moves == 2);
    CHECK(same_pose(&state));
    return true;
}

static bool test_f_no_known_route_to_package(void) {
    MissionState state;
    Position package = {15, 14};
    reset_world();
    CHECK(mission_init(&state, &package, 1, 20));
    CHECK(mission_run(&state) == MISSION_BFS_FAILED);
    CHECK(state.dfs.status == MAZE_DFS_EXPLORED_ALL && state.dfs.next_package == 0);
    CHECK(mission_total_moves(&state) == 0 && same_pose(&state));
    return true;
}

static bool test_g_move_limit(void) {
    MissionState state;
    Position package = {15, 15};
    reset_world(); make_l_corridor();
    CHECK(mission_init(&state, &package, 1, 3));
    CHECK(mission_run(&state) == MISSION_MOVE_LIMIT);
    CHECK(state.dfs.status == MAZE_DFS_MOVE_LIMIT && !state.delivery_started);
    CHECK(state.dfs.moves == 3 && mission_total_moves(&state) == 3);
    CHECK(state.maze.mouse.x == 0 && state.maze.mouse.y == 3 && same_pose(&state));
    return true;
}

static bool test_g_bfs_move_limit(void) {
    MissionState state;
    Position packages[] = {{1, 0}, {0, 1}};
    reset_world(); make_deferred_package_maze();
    CHECK(mission_init(&state, packages, 2, 63));
    CHECK(mission_run(&state) == MISSION_MOVE_LIMIT);
    CHECK(state.dfs.status == MAZE_DFS_EXPLORED_ALL && state.delivery_started);
    CHECK(state.dfs.moves == 62 && mission_bfs_moves(&state) == 1);
    CHECK(mission_total_moves(&state) == 63 && world.moves == 63);
    CHECK(mission_collected_packages(&state) == 2);
    CHECK(same_position(state.maze.mouse, (Position){0, 1}) && same_pose(&state));
    return true;
}

static bool test_h_failed_move_and_sensor(void) {
    MissionState state;
    reset_world(); open_edge(0, 0, NORTH);
    world.fail_move_on_attempt = 1;
    CHECK(mission_init(&state, NULL, 0, 20));
    CHECK(mission_run(&state) == MISSION_DFS_FAILED);
    CHECK(mission_total_moves(&state) == 0 && same_pose(&state));
    reset_world(); open_edge(0, 0, NORTH);
    world.fail_sensor_after_moves = 0;
    CHECK(mission_init(&state, NULL, 0, 20));
    CHECK(mission_run(&state) == MISSION_SETUP_FAILED);
    CHECK(mission_total_moves(&state) == 0 && same_pose(&state));
    return true;
}

static bool test_h_bfs_move_and_sensor_failure(void) {
    MissionState state;
    Position packages[] = {{1, 0}, {0, 1}};
    reset_world(); make_deferred_package_maze();
    world.fail_move_on_attempt = 63;
    CHECK(mission_init(&state, packages, 2, 200));
    CHECK(mission_run(&state) == MISSION_BFS_FAILED);
    CHECK(state.delivery_started && state.dfs.moves == 62);
    CHECK(mission_total_moves(&state) == 62 && same_pose(&state));
    reset_world(); make_deferred_package_maze();
    world.fail_sensor_after_moves = 63;
    CHECK(mission_init(&state, packages, 2, 200));
    CHECK(mission_run(&state) == MISSION_BFS_FAILED);
    CHECK(state.delivery_started && mission_total_moves(&state) == 63);
    CHECK(same_pose(&state));
    return true;
}

int main(void) {
    struct { const char *name; bool (*run)(void); } cases[] = {
        {"A ordered two packages", test_a_ordered_two_packages},
        {"B early later package not counted", test_b_early_later_package_not_counted},
        {"C BFS resumes missing package", test_c_bfs_resumes_missing_package},
        {"D packages complete without reachable drop", test_d_packages_complete_without_drop},
        {"E all packages collected at drop", test_e_all_collected_at_drop},
        {"F no known route to package", test_f_no_known_route_to_package},
        {"G move limit", test_g_move_limit},
        {"G BFS move limit", test_g_bfs_move_limit},
        {"H failed move and sensor", test_h_failed_move_and_sensor},
        {"H BFS move and sensor failure", test_h_bfs_move_and_sensor_failure},
        {"2 packages", test_packages_2},
        {"4 packages", test_packages_4},
        {"6 packages", test_packages_6},
        {"8 packages", test_packages_8},
        {"10 packages", test_packages_10}
    };
    int failures = 0;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        bool passed = cases[i].run();
        printf("%s: %s\n", passed ? "PASS" : "FAIL", cases[i].name);
        failures += !passed;
    }
    printf("%zu mission tests, %d failures\n", sizeof(cases) / sizeof(cases[0]), failures);
    return failures ? 1 : 0;
}
