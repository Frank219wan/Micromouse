#include "maze.h"

#include <assert.h>
#include <stdio.h>

static void assert_same(const Maze *a, const Maze *b) {
    assert(a->mouse.x == b->mouse.x && a->mouse.y == b->mouse.y);
    assert(a->heading == b->heading);
    for (int y = 0; y < MAZE_SIZE; ++y) {
        for (int x = 0; x < MAZE_SIZE; ++x) {
            assert(a->cells[y][x].visited == b->cells[y][x].visited);
            for (int d = 0; d < 4; ++d)
                assert(a->cells[y][x].wall[d] == b->cells[y][x].wall[d]);
        }
    }
}

int main(void) {
    Maze maze;
    maze_init(&maze);
    /* All 256 cells: distinguish perimeter walls from unknown internal edges. */
    for (int y = 0; y < MAZE_SIZE; ++y) {
        for (int x = 0; x < MAZE_SIZE; ++x) {
            assert(maze.cells[y][x].visited == (x == 0 && y == 0));
            for (int d = 0; d < 4; ++d) {
                Position next;
                EdgeState expected = maze_neighbor(x, y, (Direction)d, &next)
                                         ? UNKNOWN : WALL;
                assert(maze.cells[y][x].wall[d] == expected);
                assert(!maze_can_move(&maze, x, y, (Direction)d));
            }
        }
    }
    assert(maze_cell(&maze, -1, 0) == NULL);
    assert(maze_cell(&maze, 0, MAZE_SIZE) == NULL);
    assert(!maze_update_edge(&maze, 0, 0, SOUTH, OPEN));
    assert(!maze_update_edge(&maze, 0, 0, (Direction)4, WALL));
    assert(!maze_update_edge(&maze, 0, 0, NORTH, UNKNOWN));

    /* Front is open, left is the west boundary, right is a wall. */
    assert(maze_observe(&maze, false, true, true));
    assert(maze.cells[1][0].wall[SOUTH] == OPEN);
    assert(!maze.cells[1][0].visited);
    Position neighbors[4];
    assert(maze_neighbors(&maze, 0, 0, true, neighbors) == 1);
    assert(neighbors[0].x == 0 && neighbors[0].y == 1);
    assert(maze_record_forward(&maze));
    assert(maze.mouse.x == 0 && maze.mouse.y == 1);
    assert(maze.cells[1][0].visited);

    /* Backtracking uses known open edges even when the destination was visited. */
    maze_record_right_turn(&maze);
    maze_record_right_turn(&maze);
    assert(maze.heading == SOUTH);
    assert(maze_neighbors(&maze, 0, 1, true, neighbors) == 0);
    assert(maze_neighbors(&maze, 0, 1, false, neighbors) == 1);
    assert(maze_record_forward(&maze));
    assert(maze.mouse.x == 0 && maze.mouse.y == 0);
    assert(!maze_record_forward(&maze));
    maze_record_left_turn(&maze);
    maze_record_left_turn(&maze);
    assert(maze.heading == NORTH);

    /* A contradictory reading must not partially modify the map. */
    Maze before = maze;
    assert(!maze_observe(&maze, true, true, true));
    assert_same(&maze, &before);

    /* Exercise front/left/right conversion and symmetric updates in all headings. */
    for (int d = 0; d < 4; ++d) {
        maze_init(&maze);
        maze.mouse = (Position){5, 5};
        maze.heading = (Direction)d;
        assert(maze_observe(&maze, true, false, true));
        assert(maze.cells[5][5].wall[d] == WALL);
        assert(maze.cells[5][5].wall[maze_left((Direction)d)] == OPEN);
        assert(maze.cells[5][5].wall[maze_right((Direction)d)] == WALL);
        assert(maze.cells[5][5].wall[maze_opposite((Direction)d)] == UNKNOWN);
        for (int edge = 0; edge < 4; ++edge) {
            Position next;
            assert(maze_neighbor(5, 5, (Direction)edge, &next));
            assert(maze.cells[5][5].wall[edge] ==
                   maze.cells[next.y][next.x].wall[maze_opposite((Direction)edge)]);
        }
    }
    maze_init(&maze);
    assert(maze_update_edge(&maze, 4, 4, NORTH, OPEN));
    before = maze;
    assert(!maze_observe(&maze, false, false, false)); /* West boundary conflict. */
    assert_same(&maze, &before);
    maze_init(&maze);
    assert(maze.cells[5][4].wall[SOUTH] == UNKNOWN);
    puts("PASS: initialization, directions, symmetry, bounds, rollback, neighbors, movement");
    return 0;
}
