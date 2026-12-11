#include <stdio.h>
#include <stdlib.h>
#include "API.h"

/*
 * ERA213 Micromouse Pick-and-Drop -- single-file submission (strict two-phase).
 * Move-saving DFS options are switched on below (lazy end, stack shortcut,
 * target-guided order); they never switch back and forth between DFS and BFS.
 *
 *   Phase 1  DFS  (explicit Stack + Visited + stack backtracking) builds the
 *                 2D wall map and collects packages strictly in array order.
 *                 It stops ONLY when
 *                   Condition A: every package is collected AND the drop-off
 *                                (15,15) has been discovered (visited), or
 *                   Condition B: every reachable cell has been explored
 *                                (no cell on the stack has an unvisited
 *                                OPEN neighbour; with DFS_LAZY_END 0 this
 *                                is detected only when the stack is empty).
 *   Phase 2  BFS  (Queue) over known OPEN passages only: fewest moves, ties
 *                 broken by fewest turns. Visits each remaining package in
 *                 order, then the drop-off. BFS never returns to DFS; if no
 *                 known route exists the mission fails and is reported.
 *
 * Only API.h from the simulator is used. Only API_moveForward() and the
 * API_wall*() / API_maze*() return values are read, because API_turnLeft(),
 * API_turnRight(), API_setWall(), API_setColor() and API_setText() are void in
 * the original mms-c API. stdout belongs to the simulator; every log line is
 * written to stderr.
 */

#define SIZE 16
/*
 * Safety guard only. The tournament has no move limit (ranking is by total
 * moves, then total turns), so this is set far above any real run and only
 * stops a runaway program. The lecturer may change it to a common limit.
 */
#define MAX_MOVES 100000

/*
 * Move-saving options (candidates; see submission/candidates/README.md).
 * All of them keep the strict rules: one DFS phase (Stack, Visited,
 * backtracking) that stops only on Condition A or B, then BFS, never back.
 *
 * DFS_LAZY_END       1 = stop DFS with Condition B as soon as no cell on the
 *                    stack has an unvisited OPEN neighbour, i.e. the moment
 *                    every reachable cell has been explored. 0 = also walk the
 *                    rest of the stack back to (0,0) first (explores nothing).
 * DFS_STACK_SHORTCUT 1 = while backtracking, if a cell further down the stack
 *                    is an OPEN neighbour of the mouse, step straight to it
 *                    (pop the cells in between, all fully explored). Uses the
 *                    stack only; needs DFS_LAZY_END 1.
 * DFS_TARGET_GUIDED  1 = among unvisited OPEN neighbours, try the one closest
 *                    (Manhattan) to the next package (or the drop-off) first;
 *                    ties go to the neighbour needing the fewest turns.
 *                    0 = fixed North, East, South, West order.
 */
#define DFS_LAZY_END 1
#define DFS_STACK_SHORTCUT 1
#define DFS_TARGET_GUIDED 1

typedef struct {
    int x;
    int y;
} Point;

/* The lecturer changes this line for each tournament round: 2, 4, 6, 8, 10 packages. */
static const Point PACKAGES[] = {{3, 4}, {10, 2}, {7, 12}, {13, 9}};
static const int PACKAGE_COUNT = (int)(sizeof(PACKAGES) / sizeof(PACKAGES[0]));
static const Point DROP = {15, 15};

enum Direction { NORTH, EAST, SOUTH, WEST };
enum WallState { UNKNOWN = -1, OPEN, WALL };

/* ===================== Task 1: 2D map and wall sensing ===================== */

/* NORTH increases y; EAST increases x. maze[y][x]; walls are stored per edge. */
typedef struct {
    int walls[4];
    int visited;
} Cell;
static Cell maze[SIZE][SIZE];

/* Shared state: every module updates and uses these values. */
static Point mouse = {0, 0};
static int heading = NORTH;
static int collected = 0;
static int moves = 0;
static int turns = 0;

static const int DX[4] = {0, 1, 0, -1};
static const int DY[4] = {1, 0, -1, 0};
static const char DIR_CHAR[4] = {'n', 'e', 's', 'w'};

static int in_bounds(int x, int y)
{
    return x >= 0 && x < SIZE && y >= 0 && y < SIZE;
}

static int same_point(Point a, Point b)
{
    return a.x == b.x && a.y == b.y;
}

static int left_of(int d) { return (d + 3) % 4; }
static int right_of(int d) { return (d + 1) % 4; }
static int opposite_of(int d) { return (d + 2) % 4; }

static int is_package_or_drop(int x, int y)
{
    if (x == DROP.x && y == DROP.y) return 1;
    for (int i = 0; i < PACKAGE_COUNT; i++)
        if (PACKAGES[i].x == x && PACKAGES[i].y == y) return 1;
    return 0;
}

static void initialize_map(void)
{
    for (int y = 0; y < SIZE; y++) {
        for (int x = 0; x < SIZE; x++) {
            maze[y][x].visited = 0;
            /* Explicit UNKNOWN: OPEN is 0, so zeroed memory would mean "open". */
            for (int d = 0; d < 4; d++) maze[y][x].walls[d] = UNKNOWN;
        }
    }
    for (int i = 0; i < SIZE; i++) {
        maze[0][i].walls[SOUTH] = WALL;
        maze[SIZE - 1][i].walls[NORTH] = WALL;
        maze[i][0].walls[WEST] = WALL;
        maze[i][SIZE - 1].walls[EAST] = WALL;
    }
    mouse.x = 0;
    mouse.y = 0;
    heading = NORTH;
    maze[0][0].visited = 1;
}

/* Record one edge on both shared sides. Returns 0 if it contradicts the map. */
static int set_edge(int x, int y, int d, int state)
{
    int nx = x + DX[d];
    int ny = y + DY[d];
    int has_neighbor = in_bounds(nx, ny);
    int old = maze[y][x].walls[d];

    if (!has_neighbor && state == OPEN) return 0;
    if (old != UNKNOWN && old != state) return 0;
    if (has_neighbor) {
        int other = maze[ny][nx].walls[opposite_of(d)];
        if (other != UNKNOWN && other != state) return 0;
    }
    maze[y][x].walls[d] = state;
    if (has_neighbor) maze[ny][nx].walls[opposite_of(d)] = state;
    return 1;
}

/* An edge is passable only when it is known OPEN on both sides. */
static int can_move(int x, int y, int d)
{
    int nx = x + DX[d];
    int ny = y + DY[d];
    if (!in_bounds(x, y) || !in_bounds(nx, ny)) return 0;
    return maze[y][x].walls[d] == OPEN &&
           maze[ny][nx].walls[opposite_of(d)] == OPEN;
}

/* Visual feedback only (void API calls, return values never used). */
static void show_cell(int x, int y)
{
    for (int d = 0; d < 4; d++)
        if (maze[y][x].walls[d] == WALL) API_setWall(x, y, DIR_CHAR[d]);
    if (!is_package_or_drop(x, y)) API_setColor(x, y, 'g');
}

/*
 * Read front/left/right relative to the current heading, convert them to
 * absolute directions and store both sides of each edge. All three readings
 * are checked against the map before any of them is written.
 */
static int sense_walls(void)
{
    int dirs[3];
    int states[3];
    int x = mouse.x;
    int y = mouse.y;

    dirs[0] = heading;
    dirs[1] = left_of(heading);
    dirs[2] = right_of(heading);
    states[0] = API_wallFront() ? WALL : OPEN;
    states[1] = API_wallLeft() ? WALL : OPEN;
    states[2] = API_wallRight() ? WALL : OPEN;

    for (int i = 0; i < 3; i++) {
        int d = dirs[i];
        int nx = x + DX[d];
        int ny = y + DY[d];
        int old = maze[y][x].walls[d];
        if ((!in_bounds(nx, ny) && states[i] == OPEN) ||
            (old != UNKNOWN && old != states[i]) ||
            (in_bounds(nx, ny) && maze[ny][nx].walls[opposite_of(d)] != UNKNOWN &&
             maze[ny][nx].walls[opposite_of(d)] != states[i])) {
            fprintf(stderr, "Sensor reading conflicts with the map at (%d,%d).\n", x, y);
            return 0;
        }
    }
    for (int i = 0; i < 3; i++) set_edge(x, y, dirs[i], states[i]);
    maze[y][x].visited = 1;
    show_cell(x, y);
    return 1;
}

/* ================== Movement, direction and move counting ================== */

static void turn_left(void)
{
    API_turnLeft();
    heading = left_of(heading);
    turns++;
}

static void turn_right(void)
{
    API_turnRight();
    heading = right_of(heading);
    turns++;
}

/* Turn to an absolute direction; 180 degrees counts as two 90-degree turns. */
static void face(int d)
{
    int diff = (d - heading + 4) % 4;
    if (diff == 1) {
        turn_right();
    } else if (diff == 3) {
        turn_left();
    } else if (diff == 2) {
        turn_right();
        turn_right();
    }
}

/* Next package in array order; repeats so duplicates on one cell all count. */
static void collect_here(void)
{
    while (collected < PACKAGE_COUNT && same_point(mouse, PACKAGES[collected])) {
        collected++;
        fprintf(stderr, "Collected package %d at (%d,%d) after %d moves.\n",
                collected, mouse.x, mouse.y, moves);
    }
}

/*
 * Move one cell in absolute direction d over a known OPEN edge. Counts the
 * move, enforces MAX_MOVES, senses a newly reached cell and collects packages.
 */
static int step(int d)
{
    if (!can_move(mouse.x, mouse.y, d)) {
        fprintf(stderr, "Refused move: edge (%d,%d) %c is not known open.\n",
                mouse.x, mouse.y, DIR_CHAR[d]);
        return 0;
    }
    if (moves >= MAX_MOVES) {
        fprintf(stderr, "Move limit %d reached.\n", MAX_MOVES);
        return 0;
    }
    face(d);
    if (!API_moveForward()) {
        fprintf(stderr, "Move forward failed at (%d,%d) heading %d.\n",
                mouse.x, mouse.y, heading);
        return 0;
    }
    moves++;
    mouse.x += DX[d];
    mouse.y += DY[d];
    if (!maze[mouse.y][mouse.x].visited && !sense_walls()) return 0;
    collect_here();
    return 1;
}

static int direction_between(Point from, Point to)
{
    for (int d = 0; d < 4; d++)
        if (from.x + DX[d] == to.x && from.y + DY[d] == to.y) return d;
    return -1;
}

/* ======================= Task 2: DFS with a Stack ======================== */

static Point dfs_stack[SIZE * SIZE];
static int dfs_top = 0;

static void push(Point p) { dfs_stack[dfs_top++] = p; }
static Point pop(void) { return dfs_stack[--dfs_top]; }
static Point peek(void) { return dfs_stack[dfs_top - 1]; }
static int stack_empty(void) { return dfs_top == 0; }

static int condition_a(void)
{
    return collected == PACKAGE_COUNT && maze[DROP.y][DROP.x].visited;
}

/* Choose an unvisited OPEN neighbour of the current cell, or -1 if none. */
static int choose_direction(void)
{
    int best = -1;
#if DFS_TARGET_GUIDED
    Point target = collected < PACKAGE_COUNT ? PACKAGES[collected] : DROP;
    int best_score = 0;
#endif
    for (int d = NORTH; d <= WEST; d++) {
        int nx = mouse.x + DX[d];
        int ny = mouse.y + DY[d];
        if (!can_move(mouse.x, mouse.y, d) || maze[ny][nx].visited) continue;
#if DFS_TARGET_GUIDED
        {
            /* Distance first, then the number of 90-degree turns (0, 1 or 2). */
            int turn = d == heading ? 0 : (d == opposite_of(heading) ? 2 : 1);
            int score = 4 * (abs(nx - target.x) + abs(ny - target.y)) + turn;
            if (best < 0 || score < best_score) {
                best = d;
                best_score = score;
            }
        }
#else
        return d;
#endif
    }
    return best;
}

/* 1 if cell p has an unvisited neighbour behind a known OPEN edge. */
static int has_unvisited_neighbour(Point p)
{
    for (int d = NORTH; d <= WEST; d++)
        if (can_move(p.x, p.y, d) && !maze[p.y + DY[d]][p.x + DX[d]].visited) return 1;
    return 0;
}

/*
 * Explore until Condition A or Condition B. Packages are collected on every
 * cell reached, including cells reached while backtracking.
 * Returns 1 when exploration finishes normally; 0 on failure or limit.
 */
static int explore(void)
{
    push(mouse);
    while (!stack_empty()) {
        if (condition_a()) {
            fprintf(stderr, "DFS stop: Condition A (all %d packages collected, "
                    "drop-off discovered) after %d moves, %d turns.\n",
                    PACKAGE_COUNT, moves, turns);
            return 1;
        }
        if (!same_point(peek(), mouse)) {
            fprintf(stderr, "DFS stack top does not match the mouse position.\n");
            return 0;
        }
        int d = choose_direction();
        if (d >= 0) {
            if (!step(d)) return 0;
            push(mouse);
            continue;
        }
        /* Dead end: pop this cell and physically return to its parent. */
        pop();
        if (stack_empty()) break;
#if DFS_LAZY_END
        {
            /*
             * Every visited cell has all four edges known, so an unexplored
             * reachable cell always sits next to a stack cell. If no stack
             * cell has one, Condition B already holds: walking the rest of
             * the stack back to (0,0) would explore nothing.
             */
            int k = dfs_top - 1;
            while (k >= 0 && !has_unvisited_neighbour(dfs_stack[k])) k--;
            if (k < 0) break;
#if DFS_STACK_SHORTCUT
            /*
             * Cells dfs_stack[k+1 .. top-1] are fully explored. If one of
             * them (or dfs_stack[k]) lower in the stack is an OPEN neighbour,
             * step to the lowest such cell and pop everything above it.
             */
            for (int j = k; j < dfs_top - 1; j++) {
                if (direction_between(mouse, dfs_stack[j]) >= 0 &&
                    can_move(mouse.x, mouse.y, direction_between(mouse, dfs_stack[j]))) {
                    dfs_top = j + 1;
                    break;
                }
            }
#endif
        }
#endif
        d = direction_between(mouse, peek());
        if (d < 0 || !step(d)) return 0;
    }
    fprintf(stderr, "DFS stop: Condition B (all reachable cells explored) "
            "after %d moves, %d turns; collected %d/%d.\n",
            moves, turns, collected, PACKAGE_COUNT);
    return 1;
}

/* ================= Task 3: BFS with a Queue (known map) ================== */

static int turn_cost(int from, int to)
{
    if (from == to) return 0;
    return opposite_of(from) == to ? 2 : 1;
}

/*
 * Shortest known route from the mouse to target: pass 1 is a plain BFS for
 * the minimum number of moves; pass 2 only follows edges that advance one BFS
 * layer and picks the arrival heading with the fewest turns. A route is never
 * made longer to save turns. Returns the number of cells in path, or -1.
 */
static int plan_route(Point target, Point path[SIZE * SIZE])
{
    static Point queue[SIZE * SIZE];
    static int dist[SIZE][SIZE];
    static int best_turns[SIZE][SIZE][4];
    static int parent_heading[SIZE][SIZE][4];
    const int INF = 1 << 29;
    int head = 0;
    int tail = 0;

    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++) {
            dist[y][x] = -1;
            for (int h = 0; h < 4; h++) {
                best_turns[y][x][h] = INF;
                parent_heading[y][x][h] = -1;
            }
        }
    if (same_point(mouse, target)) return 0;

    queue[tail++] = mouse;
    dist[mouse.y][mouse.x] = 0;
    while (head < tail) {
        Point cur = queue[head++];
        for (int d = NORTH; d <= WEST; d++) {
            if (!can_move(cur.x, cur.y, d)) continue;
            Point next = {cur.x + DX[d], cur.y + DY[d]};
            if (dist[next.y][next.x] >= 0) continue;
            dist[next.y][next.x] = dist[cur.y][cur.x] + 1;
            queue[tail++] = next;
        }
    }
    if (dist[target.y][target.x] < 0) return -1;

    best_turns[mouse.y][mouse.x][heading] = 0;
    for (int i = 0; i < tail; i++) {
        Point cur = queue[i];
        for (int h = 0; h < 4; h++) {
            int base = best_turns[cur.y][cur.x][h];
            if (base >= INF) continue;
            for (int d = NORTH; d <= WEST; d++) {
                if (!can_move(cur.x, cur.y, d)) continue;
                int nx = cur.x + DX[d];
                int ny = cur.y + DY[d];
                if (dist[ny][nx] != dist[cur.y][cur.x] + 1) continue;
                int candidate = base + turn_cost(h, d);
                if (candidate < best_turns[ny][nx][d]) {
                    best_turns[ny][nx][d] = candidate;
                    parent_heading[ny][nx][d] = h;
                }
            }
        }
    }

    int h = -1;
    for (int d = 0; d < 4; d++)
        if (best_turns[target.y][target.x][d] < INF &&
            (h < 0 || best_turns[target.y][target.x][d] < best_turns[target.y][target.x][h]))
            h = d;
    if (h < 0) return -1;

    int length = dist[target.y][target.x];
    Point cur = target;
    for (int i = length - 1; i >= 0; i--) {
        path[i] = cur;
        int prev_h = parent_heading[cur.y][cur.x][h];
        cur.x -= DX[h];
        cur.y -= DY[h];
        h = prev_h;
        if (i > 0 && h < 0) return -1;
    }
    return same_point(cur, mouse) ? length : -1;
}

/*
 * Move to target over known open passages, collecting any eligible package
 * crossed along the way. Returns 1 on arrival, or 0 if no known route exists
 * or movement fails. Never starts DFS again.
 */
static int go_to(Point target)
{
    static Point path[SIZE * SIZE];
    collect_here();
    int length = plan_route(target, path);
    if (length < 0) {
        fprintf(stderr, "BFS: no known route from (%d,%d) to (%d,%d).\n",
                mouse.x, mouse.y, target.x, target.y);
        return 0;
    }
    for (int i = 0; i < length; i++) {
        int d = direction_between(mouse, path[i]);
        if (d < 0 || !step(d)) return 0;
    }
    return same_point(mouse, target);
}

/* ============================ Mission ============================ */

int main(void)
{
    int success = 0;

    if (API_mazeWidth() != SIZE || API_mazeHeight() != SIZE) {
        fprintf(stderr, "This mission requires a 16 x 16 maze.\n");
        return 1;
    }
    for (int i = 0; i < PACKAGE_COUNT; i++) {
        if (PACKAGES[i].x < 0 || PACKAGES[i].x >= SIZE ||
            PACKAGES[i].y < 0 || PACKAGES[i].y >= SIZE) {
            fprintf(stderr, "Package %d is outside the maze.\n", i + 1);
            return 1;
        }
    }

    /* Visual markers only: the program must still track collection itself. */
    for (int i = 0; i < PACKAGE_COUNT; i++) {
        char label[32];
        snprintf(label, sizeof(label), "P%d", i + 1);
        API_setColor(PACKAGES[i].x, PACKAGES[i].y, 'Y');
        API_setText(PACKAGES[i].x, PACKAGES[i].y, label);
        fprintf(stderr, "Package %d: (%d,%d).\n",
                i + 1, PACKAGES[i].x, PACKAGES[i].y);
    }
    API_setColor(DROP.x, DROP.y, 'G');
    API_setText(DROP.x, DROP.y, "DROP");
    fprintf(stderr, "Drop-off: (%d,%d).\n", DROP.x, DROP.y);

    initialize_map();
    /* Sense the start cell and handle packages at (0,0) before exploring. */
    if (!sense_walls()) goto results;
    collect_here();

    /* Phase 1: DFS. Phase 2 starts only after Condition A or B. */
    if (explore()) {
        fprintf(stderr, "BFS phase starts at (%d,%d); collected %d/%d.\n",
                mouse.x, mouse.y, collected, PACKAGE_COUNT);
        /*
         * If DFS finishes before all packages are collected, revisit each
         * remaining package in order using BFS, then travel to the drop-off.
         */
        while (collected < PACKAGE_COUNT) {
            int before = collected;
            if (!go_to(PACKAGES[collected])) goto results;
            if (collected == before) {
                fprintf(stderr, "Route completed without collecting the next package.\n");
                goto results;
            }
        }
        success = go_to(DROP);
    }

results:
    fprintf(stderr, "Mission %s; collected=%d/%d; delivered=%d; "
            "position=(%d,%d); heading=%d; distance_to_drop=%d; moves=%d; turns=%d.\n",
            success ? "complete" : "incomplete", collected, PACKAGE_COUNT,
            success ? collected : 0, mouse.x, mouse.y, heading,
            abs(mouse.x - DROP.x) + abs(mouse.y - DROP.y), moves, turns);
    return success ? 0 : 1;
}
