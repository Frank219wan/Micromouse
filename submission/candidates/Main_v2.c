#include <stdio.h>
#include <stdlib.h>
#include "API.h"

/*
 * ERA213 Micromouse Pick-and-Drop -- single-file submission (strict two-phase).
 * Candidate version 2: the DFS skips branches that cannot lead to the next
 * target and returns to packages it passed too early (switches below).
 *
 *   Phase 1  DFS  (explicit Stack + Visited + stack backtracking) builds the
 *                 2D wall map and collects packages strictly in array order.
 *                 It stops ONLY when
 *                   Condition A: every package is collected AND the drop-off
 *                                (15,15) has been discovered (visited), or
 *                   Condition B: every reachable cell has been explored
 *                                (no visited cell has an unvisited OPEN
 *                                neighbour).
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
 * CANDIDATE, not the submitted Main.c. It keeps one DFS phase that stops only
 * on Condition A or B, then BFS, never back. Two switches need the lecturer's
 * OK (see README_v2.md); set one to 0 to turn that idea off.
 *
 * DFS_DEFER_BRANCHES    1 = do not enter an unexplored branch while the map
 *                       proves it cannot reach the next target. It is only
 *                       postponed: it is still explored before Condition B.
 * DFS_RETURN_TO_PACKAGE 1 = if the next package was passed too early, walk
 *                       back to it along the DFS tree and collect it, still
 *                       inside the DFS phase and without using BFS.
 */
#define DFS_DEFER_BRANCHES 1
#define DFS_RETURN_TO_PACKAGE 1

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

#define FAR_AWAY 1000000

static Point dfs_stack[SIZE * SIZE];
static int dfs_top = 0;
/* The cell each visited cell was first entered from (the DFS tree). */
static Point dfs_parent[SIZE][SIZE];
/* Estimated moves to the current target through unvisited cells only. */
static int estimate[SIZE][SIZE];
/* 1 = no unexplored branch can reach the target, so explore every branch. */
static int explore_all = 0;

static void push(Point p) { dfs_stack[dfs_top++] = p; }
static Point pop(void) { return dfs_stack[--dfs_top]; }
static int stack_empty(void) { return dfs_top == 0; }

static int condition_a(void)
{
    return collected == PACKAGE_COUNT && maze[DROP.y][DROP.x].visited;
}

/*
 * Fill estimate[][] by repeated relaxation. Unknown edges count as open, known
 * walls block, and visited cells are never entered (DFS will not re-explore
 * them). FAR_AWAY therefore proves that the branch cannot reach the target.
 */
static void update_estimates(Point target)
{
    int changed = 1;
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++) estimate[y][x] = FAR_AWAY;
    if (maze[target.y][target.x].visited) return;
    estimate[target.y][target.x] = 0;
    while (changed) {
        changed = 0;
        for (int y = 0; y < SIZE; y++) {
            for (int x = 0; x < SIZE; x++) {
                if (maze[y][x].visited) continue;
                for (int d = NORTH; d <= WEST; d++) {
                    int nx = x + DX[d];
                    int ny = y + DY[d];
                    if (!in_bounds(nx, ny) || maze[y][x].walls[d] == WALL ||
                        maze[ny][nx].visited) continue;
                    if (estimate[ny][nx] + 1 < estimate[y][x]) {
                        estimate[y][x] = estimate[ny][nx] + 1;
                        changed = 1;
                    }
                }
            }
        }
    }
}

/* 1 if direction d from visited cell p is a branch DFS should enter now. */
static int is_branch(Point p, int d)
{
    int nx = p.x + DX[d];
    int ny = p.y + DY[d];
    if (!can_move(p.x, p.y, d) || maze[ny][nx].visited) return 0;
    return explore_all || estimate[ny][nx] < FAR_AWAY;
}

static int has_branch(Point p)
{
    for (int d = NORTH; d <= WEST; d++)
        if (is_branch(p, d)) return 1;
    return 0;
}

static int any_branch(void)
{
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++) {
            Point p = {x, y};
            if (maze[y][x].visited && has_branch(p)) return 1;
        }
    return 0;
}

/* Best branch of the current cell (estimate, then fewest turns), or -1. */
static int choose_direction(Point target)
{
    int best = -1;
    int best_score = 0;
    for (int d = NORTH; d <= WEST; d++) {
        if (!is_branch(mouse, d)) continue;
        int nx = mouse.x + DX[d];
        int ny = mouse.y + DY[d];
        int turn = d == heading ? 0 : (d == opposite_of(heading) ? 2 : 1);
        int distance = estimate[ny][nx];
        if (distance >= FAR_AWAY)
            distance = SIZE * SIZE + abs(nx - target.x) + abs(ny - target.y);
        if (best < 0 || 4 * distance + turn < best_score) {
            best = d;
            best_score = 4 * distance + turn;
        }
    }
    return best;
}

/* Cells from p up to (0,0) by parent links. Returns how many. */
static int tree_chain(Point p, Point chain[SIZE * SIZE])
{
    const Point start = {0, 0};
    int n = 0;
    chain[n++] = p;
    while (!same_point(p, start)) {
        p = dfs_parent[p.y][p.x];
        chain[n++] = p;
    }
    return n;
}

/*
 * Route from the mouse to a visited cell inside the DFS tree: up to the
 * common ancestor, then down. For a cell on the stack this is plain
 * backtracking. Returns the number of cells, including the mouse's own cell.
 */
static int tree_path(Point to, Point path[2 * SIZE * SIZE])
{
    static Point up[SIZE * SIZE];
    static Point down[SIZE * SIZE];
    int nu = tree_chain(mouse, up);
    int nd = tree_chain(to, down);
    int n = 0;
    while (nu > 1 && nd > 1 && same_point(up[nu - 2], down[nd - 2])) {
        nu--;
        nd--;
    }
    for (int i = 0; i < nu; i++) path[n++] = up[i];
    for (int i = nd - 2; i >= 0; i--) path[n++] = down[i];
    return n;
}

/*
 * Walk a tree path, stepping straight to the furthest path cell that is an
 * OPEN neighbour of the mouse, then make the stack match the new position.
 */
static int walk_tree(Point to)
{
    static Point path[2 * SIZE * SIZE];
    static Point chain[SIZE * SIZE];
    int n = tree_path(to, path);
    int i = 0;
    while (i < n - 1) {
        int j = n - 1;
        int d = -1;
        for (; j > i; j--) {
            d = direction_between(mouse, path[j]);
            if (d >= 0 && can_move(mouse.x, mouse.y, d)) break;
        }
        if (j == i || !step(d)) return 0;
        i = j;
    }
    n = tree_chain(to, chain);
    while (!stack_empty()) pop();
    while (n > 0) push(chain[--n]);
    return 1;
}

/*
 * Where to backtrack to: the first cell from the top of the stack that has a
 * branch. If the stack has none, take the deferred branch with the shortest
 * tree path. Returns 0 if no branch is left anywhere.
 */
static int find_backtrack_cell(Point *cell)
{
    static Point path[2 * SIZE * SIZE];
    int best = 0;
    for (int k = dfs_top - 1; k >= 0; k--)
        if (has_branch(dfs_stack[k])) {
            *cell = dfs_stack[k];
            return 1;
        }
    for (int y = 0; y < SIZE; y++)
        for (int x = 0; x < SIZE; x++) {
            Point p = {x, y};
            if (!maze[y][x].visited || !has_branch(p)) continue;
            int n = tree_path(p, path);
            if (best == 0 || n < best) {
                best = n;
                *cell = p;
            }
        }
    return best > 0;
}

/*
 * Explore until Condition A or Condition B. Packages are collected on every
 * cell reached, including cells reached while backtracking.
 * Returns 1 when exploration finishes normally; 0 on failure or limit.
 */
static int explore(void)
{
    push(mouse);
    for (;;) {
        if (condition_a()) {
            fprintf(stderr, "DFS stop: Condition A (all %d packages collected, "
                    "drop-off discovered) after %d moves, %d turns.\n",
                    PACKAGE_COUNT, moves, turns);
            return 1;
        }
        Point target = collected < PACKAGE_COUNT ? PACKAGES[collected] : DROP;
#if DFS_RETURN_TO_PACKAGE
        /* The next package was passed too early: go back along the tree. */
        if (maze[target.y][target.x].visited) {
            if (!walk_tree(target)) return 0;
            continue;
        }
#endif
        update_estimates(target);
        explore_all = !DFS_DEFER_BRANCHES;
        if (!explore_all && !any_branch()) explore_all = 1;

        int d = choose_direction(target);
        if (d >= 0) {
            Point from = mouse;
            if (!step(d)) return 0;
            dfs_parent[mouse.y][mouse.x] = from;
            push(mouse);
            continue;
        }
        Point back;
        if (!find_backtrack_cell(&back)) break;
        if (!walk_tree(back)) return 0;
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
