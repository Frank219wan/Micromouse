# Task 1：迷宫地图模块

这是 Task 1 的参考实现，供阅读、调试和练习。作业文件明确禁止提交 AI 生成材料；请遵守课程规则，不要直接作为个人完成的作业提交。

## 文件

| 文件 | 用途 |
| --- | --- |
| `maze.h` / `maze.c` | 16 × 16 地图、位置、朝向、读墙结果转换、双向边更新和查询 |
| `mms.h` / `mms.c` | 调用 starter 的 API，确认动作成功后同步地图状态 |
| `../mms-c-master/API.h` / `API.c` | 统一的 stdin/stdout 通信、回复检查和显示命令 |
| `main.c` / `demo.h` / `demo.c` | 最小演示入口与共享实现：读取起点、显示地图、输出邻居后退出 |
| `tests/` | 地图逻辑测试和使用模拟通信端的协议测试 |
| `Makefile` / `CMakeLists.txt` | 终端和 CLion 的编译、测试配置 |

不包含 DFS、栈、BFS、队列、包裹处理或整场比赛逻辑。演示退出是正常行为，它不会自动探索完整迷宫。

## 坐标和状态

- 使用 `maze.cells[y][x]`，北为 y+1，东为 x+1。
- 方向编号是北 0、东 1、南 2、西 3；左转 +3、右转 +1、相反方向 +2，均对 4 取余。
- 每格包含四个边状态 `UNKNOWN / OPEN / WALL` 和一个 `visited`。
- `visited` 表示小鼠到过。相邻格的一条边被发现，不代表该格已经访问。
- 内部边初始化为 UNKNOWN，外围为 WALL；初始位置 (0,0)、朝北，起点已访问。
- `maze_update_edge` 同时更新相邻格的对应边。越界、开放外墙或与旧信息矛盾的更新会失败。
- `maze_observe` 把前、左、右转换成固定地图方向；三项读数全部一致才保存。
- 未观测的后方保持原状态。通过刚刚走过的通道进入新格时，后方已由共享边更新为 OPEN。

## 编译

在本目录的终端中执行：

```sh
make
```

macOS 需要已经安装可用的 C 编译工具链。Makefile 会同时编译 starter 的 `API.c`；因此要保留 `assignment-task1` 与 `mms-c-master` 的相邻目录结构，不要只复制旧的三个 `.c` 文件。

不要直接在普通终端运行演示并等待它自动移动：它需要由 MMS 启动，通过标准输入接收模拟器回复。

在 MMS 的算法配置中，将算法目录设为本文件夹；构建命令为 `make`；运行命令为 `./task1_demo`。也可以使用 starter 入口：目录设为 `mms-c-master`，构建命令 `make`，运行命令 `./task1_starter`。两个入口调用同一个 `demo.c`，地图只维护一份实现。选择 16 × 16 迷宫和默认起点 (0,0)、朝北后运行。此演示不处理运行中的 Reset；重置后请重新启动算法。

CLion 可打开项目根目录、`assignment-task1` 或 `mms-c-master` 中任意一个。CMake 提供 `task1_demo`、`task1_starter`、`test_maze` 和 `test_motion` 目标；自动化测试使用 CTest。具体步骤及组员需要的文件见项目根目录的 `Task1_接入与学习说明.md`。

## 给 DFS / BFS 组员的接口

1. `maze_init(&maze)` 初始化一次，再调用 `mms_check_dimensions()` 和 `mms_sense(&maze)`。
2. DFS 使用 `maze_neighbors(&maze, x, y, true, positions)` 获取可通行且尚未访问的相邻格，栈由 DFS 模块维护。
3. BFS 使用 `maze_neighbors(&maze, x, y, false, positions)` 获取所有已知可通行邻居；BFS 必须另外维护本次搜索的 visited / distance / parent，不能把小鼠访问记录用作搜索标记。
4. 算法决定方向后，使用 `mms_turn_left` / `mms_turn_right` 转向，再用 `mms_forward` 前进一步。
5. 每进入一个格子，调用 `mms_sense` 更新传感器信息，再做下一次决策。
6. 不要再单独调用 `maze_record_*` 更新同一次动作，否则会重复更新。记录函数是通信层内部使用的基础操作。
7. 所有 bool 接口都要检查返回值。协议错误、crash 或地图矛盾后停止本次运行，避免地图位置与物理位置失配。
8. `setWall` / `clearWall` / `setColor` 是显示指令，没有回复。日志只能输出到 stderr，不能把提示文字输出到 stdout。

`maze_cell` 返回只读格子指针，坐标非法返回 NULL。`maze_neighbors` 的输出数组必须能装四个 Position。邻居顺序为北、东、南、西。`maze_left/right/opposite` 要求传入有效方向。

组内可共同使用这些源文件。若最终要求只有一个 `.c`，整合时再合并；当前保留模块结构便于学习和调试。

## 用一个移动例子理解数据更新

1. `Maze maze;` 声明一份地图；`maze_init(&maze)` 填入初始状态。`&maze` 表示把这份地图的地址交给函数，让函数更新同一份数据。
2. 起点朝北，假设传感器返回前方无墙、左方有墙、右方有墙。`mms_sense(&maze)` 会把北面记为 OPEN，把西面和东面记为 WALL；南面原本就是外围墙。
3. 北侧共享边会同时写入 `maze.cells[0][0].wall[NORTH]` 和 `maze.cells[1][0].wall[SOUTH]`。两个下标依次是 y、x。此时知道通往 `(0,1)` 的路，但 `maze.cells[1][0].visited` 仍为 false，因为小鼠还没有进去。
4. `Position positions[4];` 用来接收最多四个相邻坐标。`size_t count = maze_neighbors(&maze, 0, 0, true, positions);` 返回有效坐标的数量；组员只读取下标 `0` 到 `count - 1`。此例得到一个邻居 `(0,1)`，查询本身不会移动小鼠。
5. 组员决定前进后调用 `mms_forward(&maze)`。函数先确认前方为已知通道，再发送命令；只有收到完整、合法的 `ack` 回复后，才把 `mouse` 改为 `(0,1)`，并将该格 `visited` 设为 true。返回 false 时停止运行。
6. 随后再次调用 `mms_sense(&maze)` 记录新格子的墙。转向同理：收到确认后才修改 `heading`，位置不变。组员不要直接改 `mouse`、`heading` 或 `cells`，也不要重复调用记录动作的函数。

## 验证

2026-11-13 接手检查：重新读取现有代码，并与本地 `mms-main/src/Window.cpp` 核对传感器、动作确认和显示协议。修复回复读取时可能把 `ack\rgarbage` 或包含空字符的回复误认为成功的问题；现在必须收到完整的一行，允许 LF / CRLF，拒绝内嵌空字符、内部回车、过长回复和未结束就断连的回复。

早期仅完成语法解析，编译曾因缺少 Xcode Command Line Tools 而受阻。用户安装工具链后，已确认 `/Library/Developer/CommandLineTools` 可用，编译器为 Apple Clang 21.0.0，目标为 arm64 macOS。

Starter 接入后，已从两个目录分别编译并运行 Make 测试，地图测试与 21 个协议场景均通过。编译参数为 `-std=c11 -Wall -Wextra -Wpedantic -Werror`，没有编译警告。还使用 CLion 自带 CMake 完成 Release 构建，CTest 的 `maze`、`protocol_demo`、`protocol_starter` 三项全部通过；Release 模式的测试断言保持启用。

随后已将现有 `mms-main` 源码构建为 `mms-main/bin/mms.app`，并在真实 MMS GUI 的内置 16 × 16 空白迷宫 `blank.num` 中验证：

- `Task1 Map Demo`：读取真实尺寸与起点传感器成功；起点显示绿色，输出位置 `(0,0)`、朝向 `0`（北），以及两个已知可通行邻居 `(0,1)`、`(1,0)`，正常退出。
- `Task1 Motion Check`：运行已有 `test_motion` 程序，前进到 `(0,1)`、右转朝东、读取传感器、前进到 `(1,1)`、左转朝北。内部断言通过，GUI 中小鼠的位置与朝向一致，输出 `PASS: acknowledged movement ends at (1,1), facing north`，正常退出。

Starter 接入后已重新验证上述移动驱动，并新增 `Task1 Starter` 配置。在 `blank.num`、`example1.num`、`example2.num` 中运行 Starter，起点邻居分别为 `(0,1)/(1,0)`、仅 `(0,1)`、仅 `(1,0)`，与迷宫文件一致，起点读墙与显示正常。这里只验证了起点及空白迷宫的固定移动，没有完整遍历练习迷宫，也没有实现 DFS/BFS 或包裹任务。模拟器源码未修改。详细结果见项目根目录的 `MMS_使用说明.md`。

有 C 编译器、make、Python 3 时执行：

```sh
make test
```

地图测试覆盖全部格子的初始状态、四种朝向、共享边一致性、边界、冲突回滚、未知边排除、访问筛选及返回已访问格。

协议测试运行真正编译出的 C 程序，模拟 MMS 回复。已通过的 21 个场景覆盖起点读墙及显示命令、尺寸错误（含高度错误与数值溢出）、前/左/右无效读数、断开连接、与边界冲突、移动 crash、左右转向失败、成功移动和转向，以及异常确认回复和 CRLF。移动测试驱动还断言非法位置或方向不会发送动作；失败移动不改变位置或目标格访问标记，失败转向不改变朝向。这些测试不代表完整 DFS/BFS 和包裹任务已经完成。
