# Member 1 复现与验收

日期：2026-11-20。环境：本机 macOS、AppleClang 21.0.0、CLion 自带 CMake、本机已有 MMS。编译标准为 C11，启用 `-Wall -Wextra -Wpedantic -Werror`。

## 在自己的电脑上构建

在仓库根目录执行（需 C 编译器、CMake、Python 3）：

```sh
cmake -S . -B build-member1 -DCMAKE_BUILD_TYPE=Release
cmake --build build-member1
ctest --test-dir build-member1 --output-on-failure
```

本机若终端找不到 cmake，可将命令替换为 `/Applications/CLion.app/Contents/bin/cmake/mac/aarch64/bin/cmake`，ctest 同目录。macOS 的编译器由 `xcode-select --install` 安装；Linux 可用系统 GCC/Clang；Windows 可用 CLion 已配置的 MinGW 或 Visual Studio 工具链。这里只提供 Windows/Linux 设置方法，未在这些系统实际运行。

## MMS 设置（避免再次配错）

1. Mouse 新建配置，Directory 填当前仓库的绝对路径。不要填旧的 Task 1 演示目录或误上传副本目录。
2. Build Command：`cmake --build build-member1 --target micromouse`。本机可换为上面的 CLion cmake 绝对路径。
3. Run Command 见下表；Windows 的单配置构建可使用 `./build-member1/micromouse.exe`，多配置生成器可能为 `./build-member1/Release/micromouse.exe`，应以实际输出路径为准。
4. **另外选择 Maze 文件**。Mouse 和 Maze 两个下拉框独立，切换一个不会自动切换另一个。
5. 点 Build、Run，看 Run Output 中收到的坐标列表和最后的 Mission 摘要；日志由 stderr 显示，不是 stdout 协议命令。

| Mouse 配置 | Maze | Run Command |
|---|---|---|
| Member1 - blank 2 | `tests/mazes/blank.num` | `./build-member1/micromouse --packages-file examples/member1/blank-2.txt` |
| Member1 - dead-end 4 | `tests/mazes/dead-end.num` | `./build-member1/micromouse --packages-file examples/member1/dead-end-4.txt` |
| Member1 - branching 6 | `tests/mazes/branching.num` | `./build-member1/micromouse --packages-file examples/member1/branching-6.txt` |
| Member1 - loop 8 | `tests/mazes/loop.num` | `./build-member1/micromouse --packages-file examples/member1/loop-8.txt` |
| Member1 - long-dead-end 10 | `tests/mazes/long-dead-end.num` | `./build-member1/micromouse --packages-file examples/member1/long-dead-end-10.txt` |

实际调用保留原来 `x y` 参数方式，文件方式只是可选项。运行中 Reset 未验收，测试时每次重新 Run。

## 自动化证据与覆盖范围

`evidence/ctest.log` 是本分支的真实 CTest 日志，包含 9 项测试。新增输入测试覆盖有效包裹顺序、容量边界、非法坐标/文件、输入探针不污染 stdout。原 7 项测试继续运行，覆盖地图初始化、四朝向、共享边、边界、冲突原子性、UNKNOWN 拒绝、动作 ack/crash/断连及 DFS/BFS 集成。

`member1_display` 的独立 Python peer 加载 .num，按实际物理位置提供三面传感器读数，并逐条验证：

- setWall 必须对应真实墙，clearWall 必须对应真实通道，坐标不得越界。
- 移动不能穿墙；实际走到的格子才能 setColor green。
- 计数、按序包裹进度、最终坐标和朝向与独立跟踪一致。
- 超过 3 步限制时不再前进；不可达包裹返回失败，不宣称完成。

这是协议验证，不能替代 GUI。五组协议结果和轨迹见 `evidence/protocol-results.json`；GUI 截图与实际摘要单独记录在下节。

## 未覆盖或不属于本次改动

没有在组员的其他电脑运行；没有未知比赛迷宫的通过保证；没有动态 DFS/BFS 切换；没有运行中 Reset 恢复。Move Limit 是否应计转向由组长与老师核实。大移动次数是原调度的表现，Member 1 本次不替组员优化路径。

## 真实 MMS GUI 验收结果

| 场景 | 包裹 | Moves | Turns | 最终位置/朝向 | 截图 |
|---|---|---:|---:|---|---|
| blank-2 | 2/2 | 538 | 65 | (15,15)，东 | [查看](evidence/blank-2.png) |
| dead-end-4 | 4/4 | 94 | 12 | (15,15)，北 | [查看](evidence/dead-end-4.png) |
| branching-6 | 6/6 | 110 | 32 | (15,15)，北 | [查看](evidence/branching-6.png) |
| loop-8 | 8/8 | 124 | 20 | (15,15)，北 | [查看](evidence/loop-8.png) |
| long-dead-end-10 | 10/10 | 178 | 36 | (15,15)，北 | [查看](evidence/long-dead-end-10.png) |

五组均观察到 Run COMPLETE，画面右上角的小鼠位置/朝向与 C 摘要一致；空白图只显示外围墙，其他图的通道、死路和已访问绿色格与所加载地图对应。逐条墙线命令的精确核对由独立协议测试补充，不能仅凭截图保证全部边状态。实际 GUI 摘要见 `evidence/gui-results.json`。

输入探针另外在真实 MMS 验证，配置与结果截图见 INPUT.md。原模式/文件模式共享同一个生产程序，不使用另写的配送算法。
