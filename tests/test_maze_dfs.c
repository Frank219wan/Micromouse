#include "MazeDfs.h"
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
    int moves, turns, attempts, wall_commands;
    bool fail_next_move, fail_next_turn, fail_sensor;
} World;

static World world;
static const int DX[4] = {0, 1, 0, -1};
static const int DY[4] = {1, 0, -1, 0};

static void reset_world(void) {
    memset(&world, 0, sizeof(world));
    for (int y = 0; y < MAZE_SIZE; ++y)
        for (int x = 0; x < MAZE_SIZE; ++x)
            for (int d = 0; d < 4; ++d) world.walls[y][x][d] = true;
}

static void open_edge(int x, int y, Direction d) {
    int nx = x + DX[d], ny = y + DY[d];
    if (!maze_in_bounds(nx, ny)) return;
    world.walls[y][x][d] = false;
    world.walls[ny][nx][maze_opposite(d)] = false;
}

static int sensed(int offset) {
    if (world.fail_sensor) return -1;
    Direction d = (Direction)((world.heading + offset + 4) % 4);
    return world.walls[world.mouse.y][world.mouse.x][d] ? 1 : 0;
}

/* Link the real Task 1 mms.c against this strict virtual simulator API. */
int API_mazeWidth(void) { return MAZE_SIZE; }
int API_mazeHeight(void) { return MAZE_SIZE; }
int API_wallFront(void) { return sensed(0); }
int API_wallLeft(void) { return sensed(-1); }
int API_wallRight(void) { return sensed(1); }
int API_moveForward(void) {
    ++world.attempts;
    if (world.fail_next_move) { world.fail_next_move = false; return 0; }
    if (sensed(0) != 0) return 0;
    world.mouse.x += DX[world.heading];
    world.mouse.y += DY[world.heading];
    ++world.moves;
    return 1;
}
int API_turnLeft(void) {
    if (world.fail_next_turn) { world.fail_next_turn = false; return 0; }
    world.heading = maze_left(world.heading);
    ++world.turns;
    return 1;
}
int API_turnRight(void) {
    if (world.fail_next_turn) { world.fail_next_turn = false; return 0; }
    world.heading = maze_right(world.heading);
    ++world.turns;
    return 1;
}
int API_setWall(int x, int y, char d) {
    (void)x; (void)y;
    if (strchr("nesw", d) == NULL) return 0;
    ++world.wall_commands;
    return 1;
}
int API_clearWall(int x, int y, char d) {
    (void)x; (void)y;
    return strchr("nesw", d) != NULL;
}
int API_setColor(int x, int y, char c) {
    (void)x; (void)y;
    return c == 'g';
}

static bool same_pose(const Maze *maze) {
    return maze->mouse.x == world.mouse.x && maze->mouse.y == world.mouse.y &&
           maze->heading == world.heading;
}

static bool run(MazeDfs *dfs) {
    for (int i = 0; i < 600 && dfs->status == MAZE_DFS_RUNNING; ++i) {
        maze_dfs_step(dfs);
        if (!same_pose(dfs->maze)) return false;
    }
    return dfs->status != MAZE_DFS_RUNNING;
}

static bool test_stack(void) {
    MazeDfsStack stack = {0};
    Position out;
    CHECK(maze_dfs_stack_is_empty(&stack));
    CHECK(!maze_dfs_stack_pop(&stack, &out));
    CHECK(!maze_dfs_stack_peek(&stack, &out));
    for (int i = 0; i < MAZE_DFS_CAPACITY; ++i)
        CHECK(maze_dfs_stack_push(&stack, (Position){i, 0}));
    CHECK(!maze_dfs_stack_push(&stack, (Position){0, 0}));
    CHECK(maze_dfs_stack_peek(&stack, &out) && out.x == MAZE_DFS_CAPACITY - 1);
    for (int i = MAZE_DFS_CAPACITY - 1; i >= 0; --i) {
        CHECK(maze_dfs_stack_pop(&stack, &out));
        CHECK(out.x == i);
    }
    return maze_dfs_stack_is_empty(&stack);
}

static bool test_shared_start_and_layout(void) {
    Maze maze; MazeDfs dfs;
    reset_world(); maze_init(&maze);
    CHECK(maze_dfs_init(&dfs, &maze, NULL, 0));
    CHECK(dfs.maze == &maze && dfs.path.size == 1);
    CHECK(maze.mouse.x == 0 && maze.mouse.y == 0 && maze.heading == NORTH);
    CHECK(maze.cells[0][0].visited && !maze.cells[0][1].visited);
    open_edge(0, 0, EAST);
    CHECK(maze_dfs_step(&dfs) == MAZE_DFS_RUNNING);
    CHECK(maze.mouse.x == 1 && maze.mouse.y == 0);
    CHECK(maze.cells[0][1].visited && !maze.cells[1][0].visited);
    CHECK(same_pose(&maze));
    return true;
}

static bool test_open_area_and_loop(void) {
    Maze maze; MazeDfs dfs;
    reset_world();
    open_edge(0, 0, NORTH); open_edge(0, 1, EAST);
    open_edge(1, 1, SOUTH); open_edge(1, 0, WEST);
    maze_init(&maze);
    CHECK(maze_dfs_init(&dfs, &maze, NULL, 0));
    CHECK(run(&dfs));
    CHECK(dfs.status == MAZE_DFS_EXPLORED_ALL && dfs.path.size == 1);
    CHECK(world.moves == 6 && world.mouse.x == 0 && world.mouse.y == 0);
    CHECK(maze.cells[1][1].visited && maze.cells[0][1].visited);
    CHECK(maze_neighbors(&maze, 0, 0, true, (Position[4]){{0}}) == 0);
    return true;
}

static bool test_corridor_and_backtrack(void) {
    Maze maze; MazeDfs dfs;
    reset_world(); open_edge(0, 0, NORTH); open_edge(0, 1, NORTH);
    maze_init(&maze);
    CHECK(maze_dfs_init(&dfs, &maze, NULL, 0));
    CHECK(run(&dfs));
    CHECK(dfs.status == MAZE_DFS_EXPLORED_ALL && world.moves == 4);
    CHECK(world.turns == 2 && maze.heading == SOUTH);
    CHECK(dfs.path.size == 1 && same_pose(&maze));
    return true;
}

static bool test_fork(void) {
    Maze maze; MazeDfs dfs;
    reset_world(); open_edge(0, 0, NORTH); open_edge(0, 0, EAST);
    maze_init(&maze);
    CHECK(maze_dfs_init(&dfs, &maze, NULL, 0));
    CHECK(run(&dfs));
    CHECK(dfs.status == MAZE_DFS_EXPLORED_ALL && world.moves == 4);
    CHECK(maze.cells[1][0].visited && maze.cells[0][1].visited);
    return true;
}

static bool test_package_revisit(void) {
    Maze maze; MazeDfs dfs;
    Position packages[] = {{1, 1}, {0, 1}};
    reset_world(); open_edge(0, 0, NORTH); open_edge(0, 1, EAST);
    maze_init(&maze);
    CHECK(maze_dfs_init(&dfs, &maze, packages, 2));
    CHECK(maze_dfs_step(&dfs) == MAZE_DFS_RUNNING && dfs.next_package == 0);
    CHECK(maze_dfs_step(&dfs) == MAZE_DFS_RUNNING && dfs.next_package == 0);
    CHECK(maze_dfs_step(&dfs) == MAZE_DFS_RUNNING && dfs.next_package == 1);
    CHECK(maze_dfs_step(&dfs) == MAZE_DFS_RUNNING && dfs.next_package == 2);
    CHECK(world.moves == 4 && same_pose(&maze));
    CHECK(run(&dfs) && dfs.status == MAZE_DFS_EXPLORED_ALL);
    return true;
}

static bool test_deferred_package_handoff(void) {
    Maze maze; MazeDfs dfs;
    Position packages[] = {{1, 0}, {0, 1}};
    reset_world(); open_edge(0, 0, NORTH); open_edge(0, 0, EAST);
    maze_init(&maze);
    CHECK(maze_dfs_init(&dfs, &maze, packages, 2));
    CHECK(run(&dfs));
    CHECK(dfs.status == MAZE_DFS_EXPLORED_ALL && dfs.next_package == 1);
    CHECK(maze.cells[1][0].visited && maze.cells[0][1].visited);
    CHECK(dfs.packages[dfs.next_package].x == 0);
    CHECK(dfs.packages[dfs.next_package].y == 1);
    return true;
}

static bool test_stop_condition(void) {
    Maze maze; MazeDfs dfs;
    Position package = {0, 1};
    reset_world();
    for (int y = 0; y < 15; ++y) open_edge(0, y, NORTH);
    for (int x = 0; x < 15; ++x) open_edge(x, 15, EAST);
    maze_init(&maze);
    CHECK(maze_dfs_init(&dfs, &maze, &package, 1));
    CHECK(run(&dfs));
    CHECK(dfs.status == MAZE_DFS_READY_FOR_BFS && dfs.next_package == 1);
    CHECK(maze_dfs_drop_discovered(&dfs));
    CHECK(maze.mouse.x == 15 && maze.mouse.y == 15 && world.moves == 30);
    return true;
}

static bool test_failed_forward(void) {
    Maze maze; MazeDfs dfs;
    reset_world(); open_edge(0, 0, NORTH);
    maze_init(&maze);
    CHECK(maze_dfs_init(&dfs, &maze, NULL, 0));
    world.fail_next_move = true;
    CHECK(maze_dfs_step(&dfs) == MAZE_DFS_ACTION_FAILED);
    CHECK(maze.mouse.x == 0 && maze.mouse.y == 0 && dfs.path.size == 1);
    CHECK(!maze.cells[1][0].visited && world.moves == 0 && same_pose(&maze));
    return true;
}

static bool test_failed_backtrack(void) {
    Maze maze; MazeDfs dfs;
    reset_world(); open_edge(0, 0, NORTH);
    maze_init(&maze);
    CHECK(maze_dfs_init(&dfs, &maze, NULL, 0));
    CHECK(maze_dfs_step(&dfs) == MAZE_DFS_RUNNING);
    world.fail_next_move = true;
    CHECK(maze_dfs_step(&dfs) == MAZE_DFS_ACTION_FAILED);
    CHECK(maze.mouse.y == 1 && dfs.path.size == 2);
    CHECK(world.moves == 1 && same_pose(&maze));
    return true;
}

static bool test_failed_turn_or_sensor(void) {
    Maze maze; MazeDfs dfs;
    reset_world(); open_edge(0, 0, EAST);
    maze_init(&maze);
    CHECK(maze_dfs_init(&dfs, &maze, NULL, 0));
    world.fail_next_turn = true;
    CHECK(maze_dfs_step(&dfs) == MAZE_DFS_ACTION_FAILED);
    CHECK(maze.heading == NORTH && world.heading == NORTH && world.moves == 0);
    reset_world(); maze_init(&maze);
    CHECK(maze_dfs_init(&dfs, &maze, NULL, 0));
    world.fail_sensor = true;
    CHECK(maze_dfs_step(&dfs) == MAZE_DFS_ACTION_FAILED);
    CHECK(maze.mouse.x == 0 && maze.mouse.y == 0 && world.moves == 0);
    return true;
}

int main(void) {
    struct { const char *name; bool (*test)(void); } cases[] = {
        {"integrated stack bounds", test_stack},
        {"one Maze and cells[y][x]", test_shared_start_and_layout},
        {"open area, loop and no repeat", test_open_area_and_loop},
        {"corridor and physical backtracking", test_corridor_and_backtrack},
        {"fork", test_fork},
        {"ordered revisit", test_package_revisit},
        {"deferred package BFS handoff", test_deferred_package_handoff},
        {"DFS stopping condition", test_stop_condition},
        {"failed forward keeps pose", test_failed_forward},
        {"failed backtrack keeps stack", test_failed_backtrack},
        {"failed turn or sensor", test_failed_turn_or_sensor}
    };
    int failures = 0;
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        bool ok = cases[i].test();
        printf("%s: %s\n", ok ? "PASS" : "FAIL", cases[i].name);
        failures += !ok;
    }
    printf("%zu integration checks, %d failures\n",
           sizeof(cases) / sizeof(cases[0]), failures);
    return failures ? 1 : 0;
}
