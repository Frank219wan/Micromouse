# Task 1：数据、更新时机与组员调用

![16×16 地图和单格放大示意](maze-structure.svg)

## 1. 数据存在哪里

`Maze` 是整个任务的一份地图。`MissionState.maze` 拥有它，DFS 保存指向它的指针，BFS 也接收 `&state->maze`。`Mission.c` 没有在交接时复制/初始化另一张地图。搜索算法不能各自用一套小鼠位置。

`cells[16][16]` 存 256 个 `Cell`，使用 `cells[y][x]`：先找第 y 行，再找第 x 列。每格的 `wall[4]` 存北、东、南、西四条边；`visited` 单独记录小鼠是否真正来过。

| 数值/方向 | 含义 |
|---|---|
| UNKNOWN=0 | 还没确认，不能通过 |
| OPEN=1 | 传感器确认可通行 |
| WALL=2 | 确认有墙 |
| NORTH=0 | y+1 |
| EAST=1 | x+1 |
| SOUTH=2 | y-1 |
| WEST=3 | x-1 |

`mouse.x/y` 是小鼠当前格坐标，`heading` 是朝向。初始化时起点 `(0,0)`、朝北；只有起点 visited=true；外围墙固定 WALL，其余边 UNKNOWN。终点是右上角 `(15,15)`。

## 2. 一次感知怎样写地图

1. 组员调用 `mms_sense(maze)`，它依次读取前、左、右传感器。
2. 三个回复都必须是合法 true/false。错误返回 -1，不能把错误转成“没有墙”。
3. `maze_observe` 将相对方向换成绝对方向。例如朝东时：前=东，左=北，右=南。
4. 在临时地图上更新。`maze_update_edge` 同时写入相邻格的反向边；有矛盾时整体拒绝，原图不变。
5. 最后保存并显示当前格。仅确认相邻格的一面，不会把相邻格 visited 设为 true。

例如 `(0,0)` 朝北，前无墙，则 `cells[0][0].wall[NORTH]=OPEN`，同时 `cells[1][0].wall[SOUTH]=OPEN`；`cells[1][0].visited` 仍为 false。

## 3. 一次动作怎样更新位置

`mms_forward` 先用 `maze_can_move` 确认这条共享边两侧都是 OPEN，再发送 moveForward。只有收到完整 `ack` 才更新 `mouse`，并将目标格 visited=true。失败、crash、断连不会记录一次成功前进，调用方必须停止。

转向同样先发指令、等 ack，再改变 heading，坐标不变。朝北右转后为 EAST；再成功前进一次，坐标从 `(0,0)` 变为 `(1,0)`。不能在调用 mms_* 后再次手动调用 maze_record_*，否则位置会更新两次。

组员应使用：

```c
if (!mms_turn_right(maze)) return false;
if (!mms_forward(maze)) return false;
if (!mms_sense(maze)) return false;
```

这里只说明调用顺序；是否能前进仍取决于已知 OPEN。所有返回值都要检查。

## 4. 给 DFS/BFS 的接口

- `maze_cell(maze,x,y)`：只读格子信息；非法坐标返回 NULL。
- `maze_neighbors(maze,x,y,true,neighbors)`：最多 4 个已知可通行且小鼠没到过的邻居，供 DFS。
- `maze_neighbors(maze,x,y,false,neighbors)`：所有已知通道邻居，供 BFS；输出数组容量必须至少为 4。
- BFS 自己的 discovered/distance/parent 属于本次搜索，不能覆盖地图的 visited。既有 BFS 使用独立搜索数组，查路不会让小鼠“凭空到过”某格。

## 5. 怎样看 MMS 画面

绿色是 visited 格子，蓝色箭头是模拟器实际小鼠。`setWall/clearWall` 只是显示指令，没有回复；它们不替代 C 内存地图。MMS 还会以淡色显示真实但程序未声明的墙；淡墙不代表 C 已知有墙，C 的 UNKNOWN 只由数组判断。

几个旧练习地图预先封闭了大量格子，所以画面像规则网格、绿色仅有细长走廊。新加入的 blank.num 只有四周边界墙，适合核对“空白地图”。切换 Mouse 不会自动切换 Maze，两项必须按验收表配对。
