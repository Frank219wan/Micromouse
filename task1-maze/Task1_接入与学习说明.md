# Task 1：接入与学习说明

## 从哪里开始

当前结构由已有地图模块与新加入的 mms-c starter 连接而成，原模板保存在 `mms-c-master/original/`，模拟器源码未修改。

| 文件 | 你阅读时关注什么 |
| --- | --- |
| `mms-c-master/Main.c` | Starter 主入口，调用 `task1_run_demo()` |
| `assignment-task1/demo.c` | 初始化地图、读取起点、查询邻居；组员之后在这里接入算法 |
| `assignment-task1/maze.h` | `Cell`、`Position`、`Maze` 的定义与地图接口 |
| `assignment-task1/maze.c` | 真正保存和更新二维数组地图的逻辑 |
| `assignment-task1/mms.c` | 调用传感器/动作 API，并把结果同步到同一份地图 |
| `mms-c-master/API.c` | 向 MMS 发命令、刷新 stdout、检查回复 |

调用顺序是 `Main.c → demo.c → mms.c → API.c → MMS`；`mms.c` 收到成功结果后调用 `maze.c` 更新数据。查询地图直接调用 `maze.c`，不需要向 MMS 请求数据。

## 数据到底存在哪里

`demo.c` 中的 `Maze maze;` 声明一份完整地图。`maze_init(&maze)` 把地图地址传进去，初始化后所有函数都使用这一份地图。

```c
typedef struct {
    Cell cells[16][16];
    Position mouse;
    Direction heading;
} Maze;
```

- `cells[y][x]` 是第 y 行、第 x 列的格子。每格的 `wall[4]` 保存北、东、南、西四条边；`visited` 保存小鼠是否到过。
- `mouse.x`、`mouse.y` 是当前位置；`heading` 是朝向：北 0、东 1、南 2、西 3。
- `UNKNOWN` 表示还不知道，`OPEN` 表示确认有通道，`WALL` 表示确认有墙。
- 起点 `(0,0)` 已访问；内部边未知，外围边有墙。

例如发现 `(0,0)` 北方有通道，就同步保存 `cells[0][0].wall[NORTH] = OPEN` 和 `cells[1][0].wall[SOUTH] = OPEN`。但此时 `cells[1][0].visited` 仍为 false；直到小鼠实际进入 `(0,1)`，才改为 true。

不要直接修改这些成员来模拟动作，应通过下面的接口更新。

## 如何与组员的算法连接

### 启动：只初始化一次

```c
Maze maze;
maze_init(&maze);
if (!mms_check_dimensions() || !mms_sense(&maze)) {
    return 1;
}
```

`mms_sense` 读取前、左、右三面，按当前朝向转换为地图的固定方向。读数必须全部有效、且与旧地图不矛盾，才一起保存。通信或地图检查失败时停止，不继续做动作。

### 查询：不移动小鼠

```c
Position next[4];
size_t count = maze_neighbors(&maze, maze.mouse.x, maze.mouse.y,
                              true, next);
```

`next` 是能装四个坐标的数组；`count` 是实际找到几个，只有下标 `0` 至 `count - 1` 有效。顺序是北、东、南、西，未知边不会出现在结果里。

DFS 传 `true`，获取已知可通行且小鼠尚未访问的邻居，再由 DFS 模块管理栈和回溯。回溯到已访问格时可以查询 `maze_can_move`，不要用“仅未访问邻居”来排除回程。

BFS 传 `false`，获取全部已知通道邻居。BFS 自己另建本次搜索的 `visited`、`distance`、`parent`；不能改地图的 `Cell.visited` 来代替搜索标记。找到的最短路仅针对当前已知地图。

查询任意格子时可调用 `const Cell *cell = maze_cell(&maze, x, y);`。先检查是否为 NULL，再读取 `cell->visited` 或 `cell->wall[方向]`。

### 动作：由组员选择方向

组员决定动作后，调用 `mms_turn_left(&maze)`、`mms_turn_right(&maze)` 或 `mms_forward(&maze)`，每个返回值都必须检查。

```c
/* 这里只演示“前方已知可走时走一步”，不是 DFS/BFS。 */
if (maze_can_move(&maze, maze.mouse.x, maze.mouse.y, maze.heading)) {
    if (!mms_forward(&maze)) return 1;
    if (!mms_sense(&maze)) return 1;
}
```

前进收到完整 `ack` 后才更新 `mouse` 并把目标格设为已访问。转向收到 `ack` 后只更新 `heading`。随后读墙才能知道新格的其他边。`crash`、错误回复、断连和地图冲突都应停止本次运行；通信失败时实际位置可能已与记录不同，不能擅自重试。

不要同时直接调用 `API_moveForward` 或 `API_turn*`，它们只发送动作，不更新地图；也不要再调用 `maze_record_*` 重复记录同一次动作。

## Starter API 改了什么

原模板的通信使用 `fgets`，但未检查读取是否成功，无效墙面回复会被当作 false；转向函数忽略了确认结果。当前版本保留 `API_*` 名称，统一使用完整行校验，支持 LF/CRLF，拒绝非法、过长、含空字符或未结束的回复。

| API 类型 | 返回值 |
| --- | --- |
| `API_mazeWidth/Height` | 成功返回尺寸，错误返回 -1 |
| `API_wallFront/Left/Right`、`API_wasReset` | 1=true，0=false，-1=错误 |
| 移动、转向、Reset 确认 | 1=收到 ack，0=失败 |
| 显示命令 | 1=成功发送，0=输出失败；没有模拟器回复 |

原先的 `void` 转向/显示函数现在返回 `int`，声明都已同步更新。组员优先使用 `mms_*`，不需要自己处理这些底层返回值。原来的贴墙示例有警告，并且不维护 Task 1 地图，因此不参与当前构建。

## 交给组员哪些文件

需要的源文件是 `maze.c`、`mms.c` 和 starter 的 `API.c`，配套头文件是 `maze.h`、`mms.h`、`API.h`。演示入口另需 `demo.c`、`demo.h` 及一个 `main` 文件。

保留两个相邻目录并一起交接最方便。一个可执行程序只能编译一个 `main`；组员整合自己的主程序时，不要再同时编译 `Main.c` 和 `main.c`。不要用 `*.c` 递归编译 `original/` 或测试文件。

## 在 CLion 中操作

1. 选择 Open，打开本项目根目录，或直接打开 `mms-c-master`；不要新建空项目。
2. 加载 CMake，使用已经安装的 Apple Clang 工具链。
3. 编译 `task1_starter`；`task1_demo` 是同一逻辑的另一个入口。
4. 运行 `test_maze` 可以直接测试地图。运行全部 CTest 测试还能验证通信，无需 MMS 界面。
5. `task1_starter` 和 `test_motion` 需要 MMS 回复，直接点击普通 Run 可能等待输入。用 MMS 运行时使用 Makefile 生成的程序，具体配置见 `MMS_使用说明.md`。

## 当前范围

Task 1 提供二维数组地图、位置与朝向、传感器更新、已访问与未知状态、边界与共享边检查，以及 DFS/BFS 查询接口。最小演示读完起点就退出，移动驱动只执行固定路线。完整 DFS/BFS、包裹顺序、配送任务、Word 报告和 PPT 不在本次实现范围内。

当前不支持运行中的 Reset；重新点击 Run 启动新进程才会重新初始化地图。公开模板的来源和许可证保留，课程提交要求仍以老师规则为准。
