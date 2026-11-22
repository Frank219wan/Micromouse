#include "Mission.h"
#include "API.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TRACE_CAPACITY 8192

typedef struct {
    bool wall[MAZE_SIZE][MAZE_SIZE][4];
    Position mouse;
    Direction heading;
    size_t moves;
    size_t turns;
    Position trace[TRACE_CAPACITY];
    unsigned char phase_trace[TRACE_CAPACITY];
    bool fail_next_move;
    bool fail_sensor;
} World;

static World world;
static Maze handoff_maze;
static bool handoff_captured;
static bool audit_violation;
static int active_phase;
static bool use_custom_packages;
static Position custom_packages[10];
static enum { SUMMARY, TRACE, HANDOFF_MAP } output_mode;
static const int DX[4] = {0, 1, 0, -1};
static const int DY[4] = {1, 0, -1, 0};

static void reset_world(void) {
    memset(&world, 0, sizeof(world));
    handoff_captured = false;
    audit_violation = false;
    active_phase = 0;
    for (int y = 0; y < MAZE_SIZE; ++y)
        for (int x = 0; x < MAZE_SIZE; ++x)
            for (int d = 0; d < 4; ++d) world.wall[y][x][d] = true;
}

void experiment_dfs_handoff(const MissionState *state) {
    handoff_maze = state->maze;
    handoff_captured = true;
}

void experiment_dynamic_checkpoint(const MissionState *state) {
    const MazeDfsStack *path = &state->dfs.path;
    if (path->size == 0 || path->size > MAZE_DFS_CAPACITY ||
        state->maze.mouse.x != world.mouse.x ||
        state->maze.mouse.y != world.mouse.y ||
        state->maze.heading != world.heading ||
        state->dfs.next_package > state->dfs.package_count) {
        audit_violation = true;
        return;
    }
    Position top = path->items[path->size - 1];
    if (top.x != world.mouse.x || top.y != world.mouse.y) audit_violation = true;
    for (size_t i = 0; i < path->size; ++i) {
        Position p = path->items[i];
        if (!maze_in_bounds(p.x, p.y) || !state->maze.cells[p.y][p.x].visited) {
            audit_violation = true;
            break;
        }
        if (i == 0) continue;
        Position previous = path->items[i - 1];
        bool connected = false;
        for (int d = 0; d < 4; ++d) {
            Position next;
            if (maze_neighbor(previous.x, previous.y, (Direction)d, &next) &&
                next.x == p.x && next.y == p.y &&
                maze_can_move(&state->maze, previous.x, previous.y, (Direction)d))
                connected = true;
        }
        if (!connected) { audit_violation = true; break; }
    }
    /* Optional black-box evidence for pre-merge trajectory review. Only
       observed Maze state is logged; the hidden test world's walls are not. */
    if (getenv("ERA213_TRACE_CHECKPOINTS") != NULL) {
        size_t visited = 0, frontiers = 0, known_open = 0;
        for (int y = 0; y < MAZE_SIZE; ++y)
            for (int x = 0; x < MAZE_SIZE; ++x) {
                const Cell *cell = &state->maze.cells[y][x];
                Position open[4];
                visited += cell->visited ? 1u : 0u;
                if (cell->visited && maze_neighbors(&state->maze, x, y, true, open) > 0)
                    ++frontiers;
                known_open += cell->wall[NORTH] == OPEN;
                known_open += cell->wall[EAST] == OPEN;
            }
        fprintf(stderr, "CHECKPOINT,%zu,%d,%d,%d,%zu,%zu,%zu,%zu,%zu,%zu,%zu\n",
                world.moves, world.mouse.x, world.mouse.y, world.heading,
                state->dfs.path.size, visited, frontiers, known_open,
                state->delivery.next_package, state->dynamic_bfs_routes,
                state->dynamic_dfs_restarts);
    }
}

void experiment_dynamic_phase(int phase) { active_phase = phase; }

static void open_edge(int x, int y, Direction direction) {
    int nx = x + DX[direction], ny = y + DY[direction];
    if (!maze_in_bounds(nx, ny)) return;
    world.wall[y][x][direction] = false;
    world.wall[ny][nx][maze_opposite(direction)] = false;
}

static bool load_num(const char *directory, const char *name) {
    char path[1024];
    if (snprintf(path, sizeof(path), "%s/%s.num", directory, name) >=
        (int)sizeof(path)) return false;
    FILE *file = fopen(path, "r");
    if (file == NULL) return false;
    bool seen[MAZE_SIZE][MAZE_SIZE] = {{false}};
    for (int i = 0; i < MAZE_DFS_CAPACITY; ++i) {
        int x, y, walls[4];
        if (fscanf(file, "%d %d %d %d %d %d", &x, &y, &walls[0], &walls[1],
                   &walls[2], &walls[3]) != 6 || !maze_in_bounds(x, y) ||
            seen[y][x]) { fclose(file); return false; }
        seen[y][x] = true;
        for (int d = 0; d < 4; ++d) {
            if (walls[d] != 0 && walls[d] != 1) { fclose(file); return false; }
            world.wall[y][x][d] = walls[d] == 1;
        }
    }
    fclose(file);
    for (int y = 0; y < MAZE_SIZE; ++y)
        for (int x = 0; x < MAZE_SIZE; ++x)
            for (int d = 0; d < 4; ++d) {
                int nx = x + DX[d], ny = y + DY[d];
                if (!seen[y][x] ||
                    (maze_in_bounds(nx, ny) &&
                     world.wall[y][x][d] != world.wall[ny][nx][(d + 2) % 4]))
                    return false;
            }
    return true;
}

static uint32_t random_next(uint32_t *state) {
    *state ^= *state << 13;
    *state ^= *state >> 17;
    *state ^= *state << 5;
    return *state;
}

static void random_maze(uint32_t seed) {
    bool visited[MAZE_SIZE][MAZE_SIZE] = {{false}};
    Position stack[MAZE_DFS_CAPACITY];
    size_t size = 1;
    stack[0] = (Position){0, 0};
    visited[0][0] = true;
    while (size != 0) {
        Position current = stack[size - 1];
        Direction choices[4];
        size_t count = 0;
        for (int d = 0; d < 4; ++d) {
            int x = current.x + DX[d], y = current.y + DY[d];
            if (maze_in_bounds(x, y) && !visited[y][x])
                choices[count++] = (Direction)d;
        }
        if (count == 0) { --size; continue; }
        Direction direction = choices[random_next(&seed) % count];
        Position next = {current.x + DX[direction], current.y + DY[direction]};
        open_edge(current.x, current.y, direction);
        visited[next.y][next.x] = true;
        stack[size++] = next;
    }
    /* Add reproducible cycles without disconnecting the spanning tree. */
    for (int y = 0; y < MAZE_SIZE; ++y)
        for (int x = 0; x < MAZE_SIZE; ++x)
            for (int d = NORTH; d <= EAST; ++d)
                if (maze_in_bounds(x + DX[d], y + DY[d]) &&
                    random_next(&seed) % 100 < 12)
                    open_edge(x, y, (Direction)d);
}

static bool make_scenario(const char *name, const char *directory) {
    reset_world();
    if (strcmp(name, "blank") == 0) {
        for (int y = 0; y < MAZE_SIZE; ++y)
            for (int x = 0; x < MAZE_SIZE; ++x) {
                open_edge(x, y, NORTH);
                open_edge(x, y, EAST);
            }
    } else if (strcmp(name, "dead-end") == 0 ||
               strcmp(name, "long-dead-end") == 0 ||
               strcmp(name, "branching") == 0 ||
               strcmp(name, "loop") == 0) {
        return load_num(directory, name);
    } else if (strcmp(name, "complex-branches") == 0) {
        for (int x = 0; x < 15; ++x) open_edge(x, 0, EAST);
        for (int y = 0; y < 15; ++y) open_edge(15, y, NORTH);
        for (int x = 2; x < 15; x += 2)
            for (int y = 0; y < 4 + x / 2; ++y) open_edge(x, y, NORTH);
    } else if (strcmp(name, "multiple-loops") == 0) {
        for (int y = 0; y < 16; ++y)
            for (int x = 0; x < 15; ++x) open_edge(x, y, EAST);
        for (int x = 0; x < 16; x += 3)
            for (int y = 0; y < 15; ++y) open_edge(x, y, NORTH);
        for (int y = 3; y < 15; y += 4)
            for (int x = 0; x < 16; ++x) open_edge(x, y, NORTH);
    } else if (strcmp(name, "reverse-targets") == 0) {
        for (int y = 0; y < 15; ++y) open_edge(0, y, NORTH);
        for (int x = 0; x < 15; ++x) open_edge(x, 0, EAST);
        for (int y = 0; y < 15; ++y) open_edge(15, y, NORTH);
        for (int x = 3; x < 15; x += 3)
            for (int y = 0; y < 7; ++y) open_edge(x, y, NORTH);
    } else if (strncmp(name, "random-", 7) == 0) {
        char *end;
        unsigned long seed = strtoul(name + 7, &end, 10);
        if ((*end != '\0' && strcmp(end, "-near") != 0 &&
             strcmp(end, "-shuffle") != 0) || seed == 0 || seed > UINT32_MAX)
            return false;
        random_maze((uint32_t)seed);
    } else return false;
    return true;
}

static bool select_packages(Position packages[10], const char *scenario) {
    Position queue[MAZE_DFS_CAPACITY];
    bool seen[MAZE_SIZE][MAZE_SIZE] = {{false}};
    size_t head = 0, tail = 1;
    queue[0] = (Position){0, 0};
    seen[0][0] = true;
    while (head < tail) {
        Position current = queue[head++];
        for (int d = 0; d < 4; ++d) {
            int x = current.x + DX[d], y = current.y + DY[d];
            if (!maze_in_bounds(x, y) || world.wall[current.y][current.x][d] ||
                seen[y][x]) continue;
            seen[y][x] = true;
            queue[tail++] = (Position){x, y};
        }
    }
    if (tail < 20 || !seen[15][15]) return false;
    /* Use three fixed orderings to expose both gains and regressions. */
    for (size_t i = 0; i < 10; ++i)
        packages[i] = queue[tail - 1 - i * (tail - 2) / 9];
    if (strstr(scenario, "-near") != NULL) {
        for (size_t i = 0; i < 10; ++i)
            packages[i] = queue[1 + i * (tail - 2) / 9];
    } else if (strstr(scenario, "-shuffle") != NULL) {
        uint32_t seed = 0x1234abcd;
        for (const unsigned char *p = (const unsigned char *)scenario; *p; ++p)
            seed = seed * 33u + *p;
        for (size_t i = 9; i > 0; --i) {
            size_t j = random_next(&seed) % (i + 1);
            Position temp = packages[i];
            packages[i] = packages[j];
            packages[j] = temp;
        }
    }
    return true;
}

static int sensed(int offset) {
    if (world.fail_sensor) return -1;
    Direction d = (Direction)((world.heading + offset + 4) % 4);
    return world.wall[world.mouse.y][world.mouse.x][d] ? 1 : 0;
}

int API_mazeWidth(void) { return MAZE_SIZE; }
int API_mazeHeight(void) { return MAZE_SIZE; }
int API_wallFront(void) { return sensed(0); }
int API_wallLeft(void) { return sensed(-1); }
int API_wallRight(void) { return sensed(1); }
int API_moveForward(void) {
    if (world.fail_next_move) return 0;
    if (sensed(0) != 0 || world.moves >= TRACE_CAPACITY) return 0;
    world.mouse.x += DX[world.heading];
    world.mouse.y += DY[world.heading];
    world.trace[world.moves] = world.mouse;
    world.phase_trace[world.moves] = (unsigned char)active_phase;
    ++world.moves;
    return 1;
}
int API_turnLeft(void) {
    world.heading = maze_left(world.heading); ++world.turns; return 1;
}
int API_turnRight(void) {
    world.heading = maze_right(world.heading); ++world.turns; return 1;
}
int API_setWall(int x, int y, char d) {
    (void)x; (void)y; return strchr("nesw", d) != NULL;
}
int API_clearWall(int x, int y, char d) {
    (void)x; (void)y; return strchr("nesw", d) != NULL;
}
int API_setColor(int x, int y, char c) {
    (void)x; (void)y; return c == 'g';
}

static bool check_choice(Position package, Position expected) {
    MissionState state;
    reset_world();
    open_edge(0, 0, NORTH);
    open_edge(0, 0, EAST);
    if (!mission_init(&state, &package, 1, 100) ||
        maze_dfs_step(&state.dfs) != MAZE_DFS_RUNNING) return false;
    return state.maze.mouse.x == expected.x &&
           state.maze.mouse.y == expected.y &&
           world.mouse.x == expected.x && world.mouse.y == expected.y &&
           state.dfs.path.size == 2 && state.dfs.moves == 1;
}

static bool self_test(void) {
#if MAZE_DFS_STRATEGY == 1 || (MAZE_DFS_STRATEGY == 2 && MAZE_DFS_ADVANTAGE == 2) || MAZE_DFS_STRATEGY == 3
    if (!check_choice((Position){1, 0}, (Position){1, 0})) return false;
#else
    if (!check_choice((Position){1, 0}, (Position){0, 1})) return false;
#endif
    if (!check_choice((Position){1, 1}, (Position){0, 1})) return false;
    MissionState state;
    Position package = {1, 0};
    reset_world(); open_edge(0, 0, NORTH); open_edge(0, 0, EAST);
    if (!mission_init(&state, &package, 1, 100) ||
        maze_dfs_step(&state.dfs) != MAZE_DFS_RUNNING ||
        maze_dfs_step(&state.dfs) != MAZE_DFS_RUNNING ||
        state.dfs.path.size != 1 || state.dfs.moves != 2 ||
        world.mouse.x != 0 || world.mouse.y != 0) return false;
    reset_world(); open_edge(0, 0, NORTH); open_edge(0, 0, EAST);
    world.fail_next_move = true;
    if (!mission_init(&state, &package, 1, 100) ||
        maze_dfs_step(&state.dfs) != MAZE_DFS_ACTION_FAILED ||
        state.dfs.path.size != 1 || state.dfs.moves != 0 ||
        state.maze.mouse.x != 0 || state.maze.mouse.y != 0 ||
        world.mouse.x != 0 || world.mouse.y != 0) return false;
    reset_world(); open_edge(0, 0, NORTH); open_edge(0, 0, EAST);
    world.fail_sensor = true;
    if (!mission_init(&state, &package, 1, 100) ||
        maze_dfs_step(&state.dfs) != MAZE_DFS_ACTION_FAILED ||
        state.dfs.moves != 0 || state.maze.mouse.x != 0 ||
        state.maze.mouse.y != 0) return false;
    return true;
}

#if defined(MISSION_DYNAMIC) && MISSION_DYNAMIC
static bool audit_map(const Maze *maze, bool require_complete) {
    bool reachable[MAZE_SIZE][MAZE_SIZE] = {{false}};
    Position queue[MAZE_DFS_CAPACITY];
    size_t head = 0, tail = 1;
    queue[0] = (Position){0, 0};
    reachable[0][0] = true;
    while (head < tail) {
        Position current = queue[head++];
        for (int d = 0; d < 4; ++d) {
            int x = current.x + DX[d], y = current.y + DY[d];
            if (!maze_in_bounds(x, y) || world.wall[current.y][current.x][d] ||
                reachable[y][x]) continue;
            reachable[y][x] = true;
            queue[tail++] = (Position){x, y};
        }
    }
    for (int y = 0; y < MAZE_SIZE; ++y)
        for (int x = 0; x < MAZE_SIZE; ++x) {
            const Cell *cell = &maze->cells[y][x];
            if (cell->visited && !reachable[y][x]) return false;
            if (require_complete && cell->visited != reachable[y][x]) return false;
            for (int d = 0; d < 4; ++d)
                if ((cell->wall[d] == OPEN && world.wall[y][x][d]) ||
                    (cell->wall[d] == WALL && !world.wall[y][x][d])) return false;
        }
    return true;
}

static bool audit_random_exhaustion(void) {
    Position target = {15, 15};
    size_t total_visited = 0;
    for (unsigned seed = 71001; seed < 71051; ++seed) {
        MissionState state;
        reset_world();
        random_maze(seed);
        world.wall[15][15][SOUTH] = true;
        world.wall[14][15][NORTH] = true;
        world.wall[15][15][WEST] = true;
        world.wall[15][14][EAST] = true;
        if (!mission_init(&state, &target, 1, (size_t)-1) ||
            mission_run(&state) != MISSION_BFS_FAILED ||
            state.dfs.status != MAZE_DFS_EXPLORED_ALL ||
            !audit_map(&state.maze, true) || audit_violation ||
            state.maze.mouse.x != world.mouse.x ||
            state.maze.mouse.y != world.mouse.y ||
            mission_total_moves(&state) != world.moves ||
            mission_total_turns(&state) != world.turns) {
            fprintf(stderr, "Reachability audit failed: seed=%u\n", seed);
            return false;
        }
        for (int y = 0; y < MAZE_SIZE; ++y)
            for (int x = 0; x < MAZE_SIZE; ++x)
                total_visited += state.maze.cells[y][x].visited ? 1u : 0u;
    }
    printf("Audited 50 mazes; reached and visited %zu cells in total\n", total_visited);
    return true;
}

static bool audit_branch_revisit(void) {
    MissionState state;
    Position packages[2] = {{1, 2}, {2, 0}};
    reset_world();
    open_edge(0, 0, NORTH);
    open_edge(0, 1, NORTH);
    open_edge(0, 2, EAST);
    open_edge(0, 0, EAST);
    open_edge(1, 0, EAST);
    for (int x = 2; x < 15; ++x) open_edge(x, 0, EAST);
    for (int y = 0; y < 15; ++y) open_edge(15, y, NORTH);
    if (!mission_init(&state, packages, 2, 4096) ||
        mission_run(&state) != MISSION_COMPLETE ||
        mission_collected_packages(&state) != 2 ||
        state.dynamic_bfs_routes < 2 || state.dynamic_dfs_restarts < 2 ||
        !audit_map(&state.maze, false) || audit_violation ||
        state.maze.mouse.x != 15 || state.maze.mouse.y != 15 ||
        state.maze.mouse.x != world.mouse.x || state.maze.mouse.y != world.mouse.y ||
        mission_total_moves(&state) != world.moves ||
        mission_total_turns(&state) != world.turns) return false;
    return true;
}

static bool dynamic_failure_tests(void) {
    MissionState state;
    Position target = {15, 15};
    Position ordered[2] = {{0, 0}, {1, 0}};
    reset_world();
    if (!mission_init(&state, &target, 1, 100) ||
        mission_run(&state) != MISSION_BFS_FAILED ||
        state.maze.mouse.x != 0 || state.maze.mouse.y != 0 || world.moves != 0)
        return false;
    /* A real BFS action failure is distinct from an unknown route. */
    reset_world();
    open_edge(0, 0, EAST);
    world.fail_next_move = true;
    if (!mission_init(&state, ordered, 2, 100) ||
        mission_run(&state) != MISSION_BFS_FAILED ||
        state.last_bfs_status != TASK3_ACTION_FAILED ||
        world.moves != 0 || state.maze.mouse.x != 0 ||
        state.maze.mouse.y != 0 || state.maze.heading != world.heading ||
        mission_total_turns(&state) != world.turns)
        return false;
    reset_world();
    world.fail_sensor = true;
    if (!mission_init(&state, &target, 1, 100) ||
        mission_run(&state) != MISSION_SETUP_FAILED || world.moves != 0)
        return false;
    reset_world();
    open_edge(0, 0, NORTH);
    world.fail_next_move = true;
    if (!mission_init(&state, &target, 1, 100) ||
        mission_run(&state) != MISSION_DFS_FAILED ||
        state.maze.mouse.x != 0 || state.maze.mouse.y != 0 || world.moves != 0)
        return false;
    reset_world();
    open_edge(0, 0, NORTH);
    open_edge(0, 1, NORTH);
    if (!mission_init(&state, &target, 1, 1) ||
        mission_run(&state) != MISSION_MOVE_LIMIT ||
        world.moves != 1 || mission_total_moves(&state) != 1 ||
        state.maze.mouse.x != world.mouse.x || state.maze.mouse.y != world.mouse.y)
        return false;
    /* Zero-length BFS pickup immediately advances to a second package. */
    reset_world();
    open_edge(0, 0, EAST);
    if (!mission_init(&state, ordered, 2, 1)) return false;
    MissionStatus zero_status = mission_run(&state);
    if (zero_status != MISSION_MOVE_LIMIT ||
        mission_collected_packages(&state) != 2 ||
        state.dynamic_bfs_moves != 1 || state.dynamic_dfs_moves != 0 ||
        world.moves != 1 || world.mouse.x != 1 || world.mouse.y != 0 ||
        state.dfs.path.size != 1 || state.dfs.path.items[0].x != 1 ||
        audit_violation) return false;
    /* A cap reached immediately after a nonzero BFS switch preserves pose. */
    ordered[0] = (Position){1, 0};
    ordered[1] = (Position){15, 15};
    reset_world();
    open_edge(0, 0, EAST);
    if (!mission_init(&state, ordered, 2, 1) ||
        mission_run(&state) != MISSION_MOVE_LIMIT ||
        mission_collected_packages(&state) != 1 ||
        state.dynamic_bfs_moves != 1 || world.moves != 1 ||
        state.maze.mouse.x != 1 || state.maze.mouse.y != 0 ||
        state.dfs.path.size != 1 || state.dfs.path.items[0].x != 1 ||
        audit_violation) return false;
    return true;
}
#endif

static bool run_case(const char *name, const char *directory,
                     size_t package_count, size_t max_moves) {
    Position packages[10];
    char package_text[128] = {0};
    MissionState state;
    if (!make_scenario(name, directory)) return false;
    if (use_custom_packages)
        memcpy(packages, custom_packages, package_count * sizeof(*packages));
    else if (!select_packages(packages, name)) return false;
    if (!mission_init(&state, packages, package_count, max_moves)) return false;
    size_t used = 0;
    for (size_t i = 0; i < package_count; ++i) {
        int written = snprintf(package_text + used, sizeof(package_text) - used,
                               "%s%d:%d", i == 0 ? "" : "|",
                               packages[i].x, packages[i].y);
        if (written < 0 || (size_t)written >= sizeof(package_text) - used)
            return false;
        used += (size_t)written;
    }
    MissionStatus status = mission_run(&state);
    size_t total_moves = mission_total_moves(&state);
    size_t total_turns = mission_total_turns(&state);
    size_t dfs_moves = state.dynamic_mode ? state.dynamic_dfs_moves : state.dfs.moves;
    size_t dfs_turns = state.dynamic_mode ? state.dynamic_dfs_turns : state.dfs.turns;
    size_t observed_collected = 0;
    bool visited_in_trace[MAZE_SIZE][MAZE_SIZE] = {{false}};
    bool had_dfs_backtrack = false, backtrack_then_bfs = false;
    visited_in_trace[0][0] = true;
    for (size_t i = 0; i < world.moves; ++i) {
        Position position = world.trace[i];
        if (world.phase_trace[i] == 1 &&
            visited_in_trace[position.y][position.x]) had_dfs_backtrack = true;
        if (world.phase_trace[i] == 2 && had_dfs_backtrack)
            backtrack_then_bfs = true;
        visited_in_trace[position.y][position.x] = true;
        if (observed_collected < package_count &&
            position.x == packages[observed_collected].x &&
            position.y == packages[observed_collected].y)
            ++observed_collected;
    }
    if (audit_violation || total_moves != world.moves || total_turns != world.turns ||
        state.maze.mouse.x != world.mouse.x ||
        state.maze.mouse.y != world.mouse.y ||
        state.maze.heading != world.heading ||
        mission_collected_packages(&state) > package_count ||
        mission_collected_packages(&state) != observed_collected ||
        total_moves > max_moves ||
        (status == MISSION_COMPLETE &&
         (mission_collected_packages(&state) != package_count ||
          world.mouse.x != 15 || world.mouse.y != 15))) return false;
    if (output_mode == HANDOFF_MAP) {
        if (!handoff_captured) return false;
        puts("x,y,visited,north,east,south,west");
        for (int y = 0; y < MAZE_SIZE; ++y)
            for (int x = 0; x < MAZE_SIZE; ++x) {
                const Cell *cell = &handoff_maze.cells[y][x];
                printf("%d,%d,%d,%d,%d,%d,%d\n", x, y, cell->visited,
                       cell->wall[NORTH], cell->wall[EAST],
                       cell->wall[SOUTH], cell->wall[WEST]);
            }
        return true;
    }
    if (output_mode == TRACE) {
        bool seen[MAZE_SIZE][MAZE_SIZE] = {{false}};
        Position previous = {0, 0};
        size_t due = 0;
        seen[0][0] = true;
        puts("step,phase,from_x,from_y,to_x,to_y,direction,kind,"
             "package_due_before_move,target_x,target_y");
        for (size_t i = 0; i < world.moves; ++i) {
            while (due < package_count &&
                   previous.x == packages[due].x &&
                   previous.y == packages[due].y) ++due;
            Position next = world.trace[i];
            Direction direction = NORTH;
            for (int d = 0; d < 4; ++d)
                if (previous.x + DX[d] == next.x &&
                    previous.y + DY[d] == next.y) direction = (Direction)d;
            bool dfs_step = state.dynamic_mode
                ? world.phase_trace[i] == 1 : i < dfs_moves;
            const char *kind = dfs_step
                ? (seen[next.y][next.x] ? "backtrack" : "explore")
                : "bfs";
            Position target = due < package_count
                ? packages[due] : (Position){15, 15};
            printf("%zu,%s,%d,%d,%d,%d,%d,%s,%zu,%d,%d\n", i + 1,
                   dfs_step ? "DFS" : "BFS", previous.x, previous.y,
                   next.x, next.y, direction, kind, due,
                   target.x, target.y);
            seen[next.y][next.x] = true;
            previous = next;
        }
        return true;
    }
    size_t handoff_visited = 0, handoff_open_edges = 0;
    if (handoff_captured)
        for (int y = 0; y < MAZE_SIZE; ++y)
            for (int x = 0; x < MAZE_SIZE; ++x) {
                const Cell *cell = &handoff_maze.cells[y][x];
                handoff_visited += cell->visited ? 1u : 0u;
                for (int d = NORTH; d <= EAST; ++d)
                    handoff_open_edges += cell->wall[d] == OPEN ? 1u : 0u;
            }
    size_t final_visited = 0, final_frontiers = 0;
    for (int y = 0; y < MAZE_SIZE; ++y)
        for (int x = 0; x < MAZE_SIZE; ++x) {
            Position neighbors[4];
            final_visited += state.maze.cells[y][x].visited ? 1u : 0u;
            final_frontiers += state.maze.cells[y][x].visited &&
                maze_neighbors(&state.maze, x, y, true, neighbors) > 0;
        }
    printf("%s,%zu,%zu,%d,%zu,%zu,%zu,%zu,%zu,%zu,%zu,%d,%d,%d,%d,%s,%zu,%d,%d,%d,%zu,%zu,%zu,%zu,%d,%zu,%zu\n",
           name, package_count, max_moves, status == MISSION_COMPLETE,
           mission_collected_packages(&state), dfs_moves,
           mission_bfs_moves(&state), total_moves, dfs_turns,
           mission_bfs_turns(&state), total_turns,
           world.mouse.x, world.mouse.y, state.dfs.status, status,
           package_text, state.dfs.next_package,
           handoff_captured ? handoff_maze.mouse.x : -1,
           handoff_captured ? handoff_maze.mouse.y : -1,
           handoff_captured ? handoff_maze.heading : -1,
           handoff_visited, handoff_open_edges,
           state.dynamic_bfs_routes, state.dynamic_dfs_restarts,
           backtrack_then_bfs, final_visited, final_frontiers);
    return true;
}

int main(int argc, char **argv) {
    if (argc >= 7 && strcmp(argv[1], "--custom") == 0) {
        if ((argc - 5) % 2 != 0 || (argc - 5) / 2 > 10) return 2;
        char *end;
        unsigned long cap = strtoul(argv[3], &end, 10);
        if (*end != '\0' || cap == 0) return 2;
        size_t count = (size_t)(argc - 5) / 2;
        for (size_t i = 0; i < count; ++i) {
            long x = strtol(argv[5 + i * 2], &end, 10);
            if (*end != '\0') return 2;
            long y = strtol(argv[6 + i * 2], &end, 10);
            if (*end != '\0' || x < 0 || x >= MAZE_SIZE ||
                y < 0 || y >= MAZE_SIZE) return 2;
            custom_packages[i] = (Position){(int)x, (int)y};
        }
        use_custom_packages = true;
        puts("maze,packages,cap,complete,collected,dfs_moves,bfs_moves,total_moves,"
             "dfs_turns,bfs_turns,total_turns,final_x,final_y,dfs_stop,"
             "mission_status,package_coordinates,dfs_collected,handoff_x,"
             "handoff_y,handoff_heading,handoff_visited,handoff_open_edges,"
             "dynamic_bfs_routes,dynamic_dfs_restarts,backtrack_then_bfs,"
             "final_visited,final_frontiers");
        return run_case(argv[2], argv[4], count, (size_t)cap) ? 0 : 1;
    }
#if defined(MISSION_DYNAMIC) && MISSION_DYNAMIC
    if (argc == 2 && strcmp(argv[1], "--reachability-audit") == 0) {
        if (!audit_random_exhaustion() || !audit_branch_revisit()) return 1;
        puts("PASS: 50 hidden random mazes and multi-cell frontier revisit");
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "--mission-self-test") == 0) {
        if (!dynamic_failure_tests()) return 1;
        puts("PASS: unreachable target, sensor failure, move failure, move limit");
        return 0;
    }
#endif
    if (argc == 2 && strcmp(argv[1], "--self-test") == 0) {
        if (!self_test()) { fprintf(stderr, "DFS choice test failed\n"); return 1; }
        puts("PASS: DFS choice and NESW tie behavior");
        return 0;
    }
    if (argc == 4 && strcmp(argv[1], "--dump-maze") == 0) {
        if (!make_scenario(argv[2], argv[3])) return 1;
        for (int y = 0; y < MAZE_SIZE; ++y)
            for (int x = 0; x < MAZE_SIZE; ++x)
                printf("%d %d %d %d %d %d\n", x, y,
                       world.wall[y][x][NORTH], world.wall[y][x][EAST],
                       world.wall[y][x][SOUTH], world.wall[y][x][WEST]);
        return 0;
    }
    if (argc == 6 && strcmp(argv[1], "--case") == 0) {
        char *count_end, *cap_end;
        unsigned long count = strtoul(argv[3], &count_end, 10);
        unsigned long cap = strtoul(argv[4], &cap_end, 10);
        if (*count_end != '\0' || *cap_end != '\0' || count < 1 ||
            count > 10 || cap == 0) return 2;
        puts("maze,packages,cap,complete,collected,dfs_moves,bfs_moves,total_moves,"
             "dfs_turns,bfs_turns,total_turns,final_x,final_y,dfs_stop,"
             "mission_status,package_coordinates,dfs_collected,handoff_x,"
             "handoff_y,handoff_heading,handoff_visited,handoff_open_edges,"
             "dynamic_bfs_routes,dynamic_dfs_restarts,backtrack_then_bfs,"
             "final_visited,final_frontiers");
        return run_case(argv[2], argv[5], (size_t)count, (size_t)cap) ? 0 : 1;
    }
    if (argc == 6 && strcmp(argv[1], "--seed-range") == 0) {
        char *end;
        unsigned long first = strtoul(argv[2], &end, 10);
        if (*end != '\0') return 2;
        unsigned long n = strtoul(argv[3], &end, 10);
        if (*end != '\0' || n == 0 || n > 1000 || first > 1000000000UL - n)
            return 2;
        unsigned long cap = strtoul(argv[4], &end, 10);
        if (*end != '\0' || cap == 0) return 2;
        puts("maze,packages,cap,complete,collected,dfs_moves,bfs_moves,total_moves,"
             "dfs_turns,bfs_turns,total_turns,final_x,final_y,dfs_stop,"
             "mission_status,package_coordinates,dfs_collected,handoff_x,"
             "handoff_y,handoff_heading,handoff_visited,handoff_open_edges,"
             "dynamic_bfs_routes,dynamic_dfs_restarts,backtrack_then_bfs,"
             "final_visited,final_frontiers");
        static const char *orders[] = {"", "-near", "-shuffle"};
        for (unsigned long seed = first; seed < first + n; ++seed)
            for (size_t order = 0; order < 3; ++order) {
                char scenario[64];
                if (snprintf(scenario, sizeof(scenario), "random-%lu%s",
                             seed, orders[order]) >= (int)sizeof(scenario)) return 1;
                for (size_t count = 2; count <= 10; count += 2)
                    if (!run_case(scenario, argv[5], count, (size_t)cap)) return 1;
            }
        return 0;
    }
    if (argc == 5 && strcmp(argv[1], "--suite") == 0) {
        const char *suite = argv[2];
        char *cap_end = NULL;
        unsigned long cap = strcmp(argv[3], "unlimited") == 0
            ? (unsigned long)SIZE_MAX : strtoul(argv[3], &cap_end, 10);
        if ((cap_end != NULL && *cap_end != '\0') || cap == 0 ||
            (strcmp(suite, "known") != 0 && strcmp(suite, "development") != 0 &&
             strcmp(suite, "holdout") != 0)) return 2;
        puts("maze,packages,cap,complete,collected,dfs_moves,bfs_moves,total_moves,"
             "dfs_turns,bfs_turns,total_turns,final_x,final_y,dfs_stop,"
             "mission_status,package_coordinates,dfs_collected,handoff_x,"
             "handoff_y,handoff_heading,handoff_visited,handoff_open_edges,"
             "dynamic_bfs_routes,dynamic_dfs_restarts,backtrack_then_bfs,"
             "final_visited,final_frontiers");
        static const char *structured[] = {
            "blank", "dead-end", "long-dead-end", "branching", "loop",
            "complex-branches", "multiple-loops", "reverse-targets",
            "random-2027-near", "random-2027", "random-2027-shuffle"
        };
        if (strcmp(suite, "known") == 0) {
            for (size_t i = 0; i < sizeof(structured) / sizeof(structured[0]); ++i)
                for (size_t count = 2; count <= 10; count += 2)
                    if (!run_case(structured[i], argv[4], count, (size_t)cap)) return 1;
        } else {
            unsigned start = strcmp(suite, "development") == 0 ? 31001u : 71001u;
            static const char *orders[] = {"", "-near", "-shuffle"};
            for (unsigned seed = start; seed < start + 25u; ++seed)
                for (size_t order = 0; order < 3; ++order) {
                    char scenario[64];
                    if (snprintf(scenario, sizeof(scenario), "random-%u%s", seed,
                                 orders[order]) >= (int)sizeof(scenario)) return 1;
                    for (size_t count = 2; count <= 10; count += 2)
                        if (!run_case(scenario, argv[4], count, (size_t)cap)) return 1;
                }
        }
        return 0;
    }
    if (argc == 6 &&
        (strcmp(argv[1], "--trace") == 0 ||
         strcmp(argv[1], "--handoff-map") == 0)) {
        char *count_end, *cap_end;
        unsigned long count = strtoul(argv[3], &count_end, 10);
        unsigned long cap = strtoul(argv[4], &cap_end, 10);
        if (*count_end != '\0' || *cap_end != '\0' || count > 10 ||
            count == 0 || cap == 0) return 2;
        output_mode = strcmp(argv[1], "--trace") == 0 ? TRACE : HANDOFF_MAP;
        return run_case(argv[2], argv[5], (size_t)count, (size_t)cap) ? 0 : 1;
    }
    bool cap_grid = argc == 4 && strcmp(argv[1], "--grid") == 0;
    if (!cap_grid && argc != 2) return 2;
    char *cap_end = NULL;
    unsigned long grid_cap = cap_grid ? strtoul(argv[3], &cap_end, 10) : 4096;
    if (grid_cap == 0 || (cap_grid && *cap_end != '\0')) return 2;
    const char *directory = cap_grid ? argv[2] : argv[1];
    static const char *scenarios[] = {
        "blank", "dead-end", "long-dead-end", "branching", "loop",
        "complex-branches", "multiple-loops", "reverse-targets",
        "random-11", "random-97", "random-2027", "random-4242",
        "random-11-near", "random-97-near", "random-2027-near",
        "random-4242-near", "random-11-shuffle", "random-97-shuffle",
        "random-2027-shuffle", "random-4242-shuffle"
    };
    puts("maze,packages,cap,complete,collected,dfs_moves,bfs_moves,total_moves,"
         "dfs_turns,bfs_turns,total_turns,final_x,final_y,dfs_stop,"
         "mission_status,package_coordinates,dfs_collected,handoff_x,"
         "handoff_y,handoff_heading,handoff_visited,handoff_open_edges,"
         "dynamic_bfs_routes,dynamic_dfs_restarts,backtrack_then_bfs,"
         "final_visited,final_frontiers");
    for (size_t i = 0; i < sizeof(scenarios) / sizeof(scenarios[0]); ++i)
        for (size_t count = 2; count <= 10; count += 2)
            if (!run_case(scenarios[i], directory, count, (size_t)grid_cap)) {
                fprintf(stderr, "Scenario failed: %s packages=%zu\n",
                        scenarios[i], count);
                return 1;
            }
    if (cap_grid) return 0;
    static const size_t caps[] = {50, 100, 200, 500};
    for (size_t i = 0; i < sizeof(caps) / sizeof(caps[0]); ++i)
        for (size_t j = 0; j < 2; ++j)
            if (!run_case(j == 0 ? "long-dead-end" : "random-2027", directory,
                          10, caps[i])) return 1;
    return 0;
}
