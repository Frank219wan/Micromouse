#ifndef TASK1_MAZE_H
#define TASK1_MAZE_H

#include <stdbool.h>
#include <stddef.h>

#define MAZE_SIZE 16 /* 固定为 16 行、16 列。 */

/* 固定地图方向，与小鼠当前朝向分开；数组下标依次为北、东、南、西。 */
typedef enum { NORTH = 0, EAST, SOUTH, WEST } Direction;
/* UNKNOWN 表示尚未知道，不能当成 OPEN 通行。 */
typedef enum { UNKNOWN = 0, OPEN, WALL } EdgeState;

typedef struct {
    EdgeState wall[4]; /* 四条边的状态，例如 wall[NORTH] 是北面。 */
    bool visited;     /* 只有小鼠实际到过该格，才标记为 true。 */
} Cell;

typedef struct {
    int x;
    int y;
} Position;

typedef struct {
    Cell cells[MAZE_SIZE][MAZE_SIZE]; /* cells[y][x]：先行 y，再列 x。 */
    Position mouse;                  /* 小鼠当前位置，不是搜索目标。 */
    Direction heading;               /* 小鼠朝向，决定前/左/右对应哪一面。 */
} Maze;

/* 启动时调用一次：内部边未知、外围有墙，小鼠在 (0,0) 朝北。 */
void maze_init(Maze *maze);
bool maze_in_bounds(int x, int y);
bool maze_valid_direction(Direction direction);
Direction maze_left(Direction direction);
Direction maze_right(Direction direction);
Direction maze_opposite(Direction direction);
bool maze_neighbor(int x, int y, Direction direction, Position *result);
/* 查询一个格子；非法坐标返回 NULL。返回只读指针，不要借此修改地图。 */
const Cell *maze_cell(const Maze *maze, int x, int y);
/* 同步设置共享边两侧；矛盾信息或开放外围墙会返回 false，不改变地图。 */
bool maze_update_edge(Maze *maze, int x, int y,
                      Direction direction, EdgeState state);
/* 将相对的前/左/右读数转换成地图方向；三项都有效才一起保存。 */
bool maze_observe(Maze *maze, bool front_wall, bool left_wall, bool right_wall);
bool maze_can_move(const Maze *maze, int x, int y, Direction direction);
/* 只查询，不移动。output 必须能装四个 Position，返回实际写入的个数。
 * true：仅返回尚未访问的可通行邻居，供 DFS 使用。
 * false：返回所有已知可通行邻居，供 BFS 使用。
 * 两种模式都排除 UNKNOWN；BFS 自己另建搜索标记，不改 Cell.visited。 */
size_t maze_neighbors(const Maze *maze, int x, int y,
                      bool unvisited_only, Position output[4]);
/* 仅供动作确认后记录状态；与 MMS 连接时让 mms_* 调用，组员不要重复调用。 */
void maze_record_left_turn(Maze *maze);
void maze_record_right_turn(Maze *maze);
bool maze_record_forward(Maze *maze);

#endif
