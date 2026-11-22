# ERA213 Micromouse 三人最终整合验收

日期：2026-11-21。结论：**CONDITIONAL READY**。完整三人程序已在独立 `integration/final-dynamic-team` worktree 中构建并通过自动化测试；五张迷宫的三版真实 MMS GUI 对照 **15/15 完成**。等长 BFS 路径优化在个别迷宫改变后续探索，仍需团队审核。未 Commit、Push 或修改 main。

## 1. 代码来源与历史

只读 `git ls-remote` 核对了真实远程 HEAD：main `ce2a07c6b71e0d9080f36849879eeddef56d2a48`、Member 1 `5bdd6002b89bc37e655815cc9e0045e65cd6b458`、Member 3 `cc8208812959fa4792e24e04e4b59c0de19e7457`。本地只读 fetch 成功；两位成员分支均从 main 分出。Member 2 原始 DFS 提交 `54da281` 已在 main 的历史中。

从 `origin/main` 新建 worktree `/Users/wansiyu/Desktop/Data Structure/Assignment/Micromouse-final-team-integration`。在此分支执行 `git merge --no-ff --no-commit origin/feature/member1-mms-input-verification-20261120 origin/task3-bfs`，Git 自动合并且无 unmerged 文件。HEAD 仍为 `ce2a07c`，MERGE_HEAD 有 **5bdd600 和 cc82088 两行**；未来经批准的本地 Commit 将以 main、Member 1、Member 3 为三个父提交，保留真实成员历史。当前修改还包括 Member 2 已验证的 Current Dynamic 源码，**尚未创建提交**。

Current Dynamic 来自原实验 worktree 的 `Mission.c/h`、`MazeDfs.c/h`，其基准独立目标是 `micromouse_dynamic`：`MAZE_DFS_STRATEGY=1`（目标引导）和 `MISSION_DYNAMIC=1`。未将实验里被否决的 NESW/Knowledge 构建目标带入正式 CMake；最终 `MazeDfs.c` 只保留 Original/目标引导两种已用选项。原实验 worktree 的未提交结果、CSV 和原正式发布 worktree均未覆盖。

## 2. 三人贡献与运行流程

| 成员 | 原始贡献 | 本次接入点 |
| --- | --- | --- |
| Member 1 | 16×16 `cells[y][x]` Maze、四向 `wall[4]`、单一 mouse/heading、MMS sensor/motion；新增 `PackageInput.c/h`、argv/文件输入、`--check-input`、GUI 输入验证 | 正式 `Main.c` 先调用 `package_input_parse()`，输入无效时 MMS 尚未启动；一个 Maze 传给 DFS、BFS |
| Member 2 | DFS + Explicit Stack、Push/Peek/Pop、Physical Backtracking；Current Dynamic 的 Frontier 恢复、DFS/BFS 切换、Stack 重建、包裹和动作计数交接 | 正式目标启用目标引导 DFS 和 Dynamic Mission；保留其已验证的探索/回溯逻辑 |
| Member 3 | FIFO Queue BFS、已知 OPEN 路径、heading-aware 等长路线少 Turns、`Task3PathStatus`/`Task3Status`、重规划和失败状态测试 | 接入 `task3_find_path_oriented()` 与 `task3_go_to_status()`；Mission 保存明确的 `last_bfs_status` |

最终流程：`PackageInput → mission_init → 单一 Maze → mms_sense → Dynamic Scheduler → DFS Stack 探索 / BFS Queue 走已知路线 → 按序虚拟收集 → (15,15)`。DFS 局部 Stack 耗尽时，在已知 OPEN 图中选择最短可达 Frontier，用 BFS 到达后以真实当前位置重建 DFS Stack 根。零长度 BFS 不重建。每次动作成功后才记录位置、Moves、Turns；stdout 只用于 MMS 协议，输入回显和任务摘要在 stderr。正式运行默认 `SIZE_MAX`，没有人为 Move Limit；`--max-moves` 仅为可选测试参数。

正式目标只有根目录 `Main.c` 一个入口、`task1-maze/assignment-task1/maze.c` 一份地图、同目录 `mms.c` 一套运动层、`task1-maze/mms-c-master/API.c` 一套协议。Demo/旧 starter 的其他 main 只在独立测试或其原目录，不编进正式程序。

## 3. 冲突与修复

Git 自动合并没有文本冲突，但发生了三处**语义冲突**：

1. **Member 1 Main 与 Dynamic 计数接口**。Member 1 的 Main 沿用旧版 `mission.dfs.moves/turns`，Dynamic 每次切换时这些字段保存累计值，不能作为 DFS 单阶段数。复现：初次整合后协议测试期望旧 `DFS status=1`，实际 Dynamic 为 `DFS status=0`，30 步分成 DFS 28/BFS 2。修复：正式 Main 对 Dynamic 使用 `dynamic_dfs_moves/turns`，同时保留 Member 1 输入解析及 stderr 回显；协议测试仍断言真实位置、动作数、包裹和故障状态，按新调度更新阶段计数预期。验证：`protocol_integration` Passed。
2. **Member 3 的细分状态与旧 bool 调用**。Current Dynamic 原用 `task3_find_path()` 和 `task3_go_to()` 的 bool 结果，无法记录 ACTION_FAILED 与 NO_KNOWN_ROUTE 的区别。修复：最小改动 Mission，使用 `task3_find_path_oriented()` 和 `task3_go_to_status()`；无已知路才继续 DFS，动作失败立即停止，Move Limit 单独返回；状态保存在 `last_bfs_status`。新增 BFS 移动失败测试核对 `TASK3_ACTION_FAILED`、位置和计数一致。验证：Dynamic failure test Passed，整场性能对照如下。
3. **构建配置**。Member 1 的 CMake/README 尚按旧固定 DFS 构建；正式 `micromouse` 现链接 `PackageInput.c` 并启用 `MAZE_DFS_STRATEGY=1 MISSION_DYNAMIC=1`。README 的手工 clang 命令同步补上模块与宏。复制 Member 3 的最新 `task3_bfs.c/h` 及其单测，保持 `task3_find_path()`、`task3_go_to()` 等兼容 API，供既有测试与成员代码使用。

未对 Member 1 的 Maze/MMS、Member 3 的 BFS 内核做风格性重写。独立 Bellman-Ford heading-state oracle 在 60 张 4×4 随机已知图、4 起始朝向、16 目标上做 **3,840 次**比较，确认新 BFS 先最少 Moves，再在等长路线中最少 Turns；UNKNOWN 不走、`visited` 不变、180° 按两次转向计。原有完整队列、255 步路径容量、越界、移动/转向失败与重规划测试继续通过。

## 4. 同条件性能

[预登记门槛](FinalTeamIntegrationPreregistration.md)在新 Holdout 运行前写入。三版均使用相同 C 虚拟 MMS、迷宫生成器、包裹顺序及 4096 **测试**上限；比较键包括迷宫名、包裹数、上限和完整坐标串，配对全部相同。旧保留集 93001–93025 与新冻结 Holdout 94001–94025 均为 25 张独立迷宫 × 每张 15 组包裹配置；`structured` 为 55 组固定场景。原始九份 CSV 在 [docs/data/team-integration](data/team-integration/)；`4096` 不是正式比赛限制。

| 数据集 | 算法 | 完成 | Avg Moves | Median | P95 | P99 | Max | Avg Turns | Max Turns | BFS 路由请求 |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 旧保留集 375 | Original | 375 | 544.29 | 590 | 714 | 760 | 808 | 367.31 | 529 | 0 |
| 旧保留集 375 | Current Dynamic | 375 | 359.75 | 378 | 592 | 664 | 716 | 242.55 | 495 | 4028 |
| 旧保留集 375 | Integrated Dynamic | 375 | **359.55** | 378 | **590** | 664 | 756 | **240.80** | 515 | 4027 |
| 新 Holdout 375 | Original | 375 | 555.58 | 596 | 712 | 786 | 858 | 372.89 | 555 | 0 |
| 新 Holdout 375 | Current Dynamic | 375 | 365.39 | 396 | 596 | 658 | 732 | 248.29 | 467 | 3882 |
| 新 Holdout 375 | Integrated Dynamic | 375 | **365.20** | **394** | 596 | 658 | 734 | **247.14** | 471 | 3882 |
| 固定 55 | Original | 55 | 292.04 | 226 | 670 | 710 | 710 | 135.71 | 454 | 0 |
| 固定 55 | Current Dynamic | 55 | 182.76 | 112 | 502 | 554 | 554 | 83.60 | 360 | 479 |
| 固定 55 | Integrated Dynamic | 55 | **182.58** | 112 | **500** | **550** | 550 | **82.22** | 350 | 478 |

整合版与 Current Dynamic 按**整场 Moves**配对：旧保留集 **5 胜/359 平/11 负**，新 Holdout **5 胜/354 平/16 负**，固定集 **4 胜/51 平/0 负**。Moves 相同且 Turns 降低的场次分别为 149、106、12。两版完成率完全一致；均值和 P95 没有超过预登记的 1% 增长门槛。

必须保留的退化：旧保留集 `random-93022-shuffle` 10 包裹，Current **716 Moves/495 Turns**，Integrated **756/515**，增加 **40 Moves/20 Turns**。两版动作在 step 65 首次分歧，机器人在 `(2,8)` 朝西、目标 `(1,9)`：旧 BFS 走 North→West，新 BFS 走 West→North。两条均为 2 Moves，新 BFS 少一次当前路线转向；但是新路线提前访问 `(1,8)`，后续 DFS/Frontier 顺序变化，整场 DFS 多 4、BFS 多 36。完整动作 Trace 在 [旧版](data/team-integration/prior-93022-current-trace.csv) 与 [整合版](data/team-integration/prior-93022-integrated-trace.csv)。新 Holdout 最大单场退化是 **+2 Moves**；这仍是得分次序下的损失，不能因平均改善而忽略。未为修复此个案去硬编码迷宫或牺牲 BFS 的已知图最短路径性质。

已知极端 `random-71008` 两包裹 `(15,0)→(13,13)`：Original **150/95**、Current Dynamic **452/311**、Integrated Dynamic **452/311**（Moves/Turns），三版虚拟 MMS 均完成。当前 Dynamic 的极端退化没有被本次整合放大，也没有被消除。正式没有 Move Limit，但迷宫分布未知，不能保证每场比 Original 快。

另按五个指定 GUI 配置做了 **15 次虚拟 MMS** 配对，全部完成；这不是 GUI。Moves（Original / Current / Integrated）：Blank 2 包裹 **538/32/32**、Branching 6 **110/46/46**、Complex Branches 8 **254/226/226**、Long Dead End 10 **178/110/110**、random-71008 2 **150/452/452**。原始每场包裹、Moves、Turns、DFS/BFS 分段和最终坐标见 [fixed-gui-config-virtual.csv](data/team-integration/fixed-gui-config-virtual.csv)。离线 oracle 已确认五组包裹与 Drop-off 均可达。

## 5. 构建、测试及 GUI 状态

- Apple Clang 严格 `-std=c11 -Wall -Wextra -Wpedantic -Werror -O2` 手工编译正式单入口，**Passed**；`--check-input 15 0 13 13` 在 stderr 打印准确顺序、stdout 空、退出码 0。
- CMake Build **Passed**；完整 CTest **16/16 Passed**，包括 Task 1 地图与协议、Member 1 输入与显示、DFS Stack/回溯、Member 3 BFS Queue、独立 BFS oracle、Dynamic 故障/可达性/多次切换、包裹配置、Full Mission、完整协议。
- Apple Clang ASan+UBSan 单独构建与完整 CTest **16/16 Passed**。
- `git diff --check` 与 `git diff --cached --check`：通过。正式目标未链接第二份 Maze、MMS、API 或 Demo main。
- **真实 mms.app：15/15 完成**。用户解锁 Mac 后，本轮在真实 GUI 对五张迷宫分别构建、运行 Original、Current Dynamic、Integrated Dynamic；各场使用同一迷宫、同一有序包裹坐标，三版均未设置 `--max-moves`。每次记录 Run Output、`COMPLETE`、包裹 N/N、最终 `(15,15)` 和 MMS Stats。详细矩阵如下，原始数值另存于 [fixed-gui-config-real.csv](data/team-integration/fixed-gui-config-real.csv)。两张临时路径迷宫与本 worktree 生成文件的 SHA256 完全一致：Complex `cb7f199d20daa5aab27902cb01ccf1497dfb9345ad7d78bdf5c639c7e7444c2f`，random-71008 `350325d7316d5791a90eef313fb050b328945a2f4eb541066a4ffd856db633e7`。

| 迷宫 / 包裹 | Original Moves / Turns | Current Dynamic | Integrated Dynamic | 三版完成 / 终点 |
| --- | ---: | ---: | ---: | --- |
| Blank / 2 | 538 / 65 | 32 / 5 | 32 / 5 | 3/3，均 N/N，`(15,15)` |
| Branching / 6 | 110 / 32 | 46 / 18 | 46 / 18 | 3/3，均 N/N，`(15,15)` |
| Long Dead End / 10 | 178 / 36 | 110 / 32 | 110 / 32 | 3/3，均 N/N，`(15,15)` |
| Complex Branches / 8 | 254 / 56 | 226 / 54 | 226 / 54 | 3/3，均 N/N，`(15,15)` |
| random-71008 / 2 | **150 / 95** | 452 / 311 | 452 / 311 | 3/3，均 N/N，`(15,15)` |

五场合计 Original **1230 Moves / 284 Turns**，Current 与 Integrated 均 **866 Moves / 420 Turns**。Dynamic 在四场减少 Moves，在 random-71008 多 **302 Moves / 216 Turns**，因此不能仅用均值掩盖退化。本轮 15 次 GUI 的 MMS `Total Distance` 均是程序 `total moves` 的两倍，`Total Turns` 与程序 `total turns` 一致；这是本机观测的 Stats 口径，不能据此断言老师的正式计分单位。已读取的新 profile 运行前 Total Distance 为 0；`Current Run Distance` 并非整场任务累计，不能代替 `Total Distance`。本轮未保存独立屏幕录像；以上证据为代理直接读取 mms.app 的 Build Output、Run Output 与 Stats，而非虚拟测试。

曾误将 `experiment_original` 测试驱动配置为 MMS Mouse，Build 成功但 Run FAILED 且无任务输出。该目标仅用于虚拟测试，**不计入上述 15 场**；随后改用原实验 worktree 的正式 `micromouse` 目标重跑并取得 Original 结果。三个可用 GUI 目标及完整命令见 [手工指南](FinalTeamMmsManualGuide.md)。

## 6. 目录、发布及答辩

最终正式结构：根目录 `Main.c`、`PackageInput.c/h`、`Mission.c/h`、`MazeDfs.c/h`、`CMakeLists.txt`；`task1-maze/assignment-task1/` 为 Maze/MMS/BFS；`task1-maze/mms-c-master/API.c/h` 为 MMS 协议；`tests/` 为独立测试；`docs/` 为报告和成员证据。未删除历史 Demo、Starter 或重复嵌套目录。Member 1 的 `duplicate-audit.json` 记录嵌套副本 **59** 项，其中 **50 identical、6 different、3 nested-only**；差异主要是 CMake、Main 和旧文档。建议另开清理 PR 逐项核对，**本轮不删除**。

答辩分工：Member 1 解释 `cells[y][x]`、`wall[4]`、UNKNOWN→OPEN/WALL 的传感器更新、单一位置/朝向以及 Run Command→argv 的包裹输入；Member 2 展示 DFS 的 Stack Push/Peek/Pop、Physical Backtracking、Frontier 与 BFS 后 Stack 重建、包裹索引和计数交接；Member 3 展示 Queue 的逐层 BFS、只走已知 OPEN、heading-aware 等长路径 Turns 动态规划，以及路径与动作失败状态。三人都应指出机器人只能使用运行时传感器，离线 .num oracle 仅属于测试。

发布顺序：先由三位成员审查各自模块与 `random-93022-shuffle` +40 的整场影响、15 场 GUI 证据和 `random-71008` +302 的旧风险；再由 Team Leader 审核当前 staged diff、确认本地三父 Merge Commit；之后单独授权 Push 新分支及创建 Draft PR，CI 通过和团队审核后再考虑合入 main。本轮**不执行 Commit、Push 或远程 PR 操作**。

## 7. 未关闭风险与结论

1. 整合版已通过五张迷宫的真实 GUI；五张是选定样本，未知比赛迷宫上的完成率仍不能由此证明。
2. Member 3 每条已知路线的 Moves/Turns 字典序最优已证明于测试范围，但更少局部 Turns 可改变已访问地图，使完整任务在少数场次增加 Moves；旧保留集最坏 +40，新 Holdout 最坏 +2。团队需确认该取舍是否接受，或另行验证不损失整场 Moves 的策略。
3. `random-71008` 的 Dynamic +302 Moves 相对 Original 仍存在。正式无 Move Limit，但比赛迷宫未知；应保留 Original 作为紧急备用，同时不要现场未经测试切换算法。
4. 三父 Merge 仍停在提交前，所有新代码与测试是本地待审查修改；嵌套重复目录未清理。

**CONDITIONAL READY**：三位成员代码已实质整合、严格构建/CTest/ASan/UBSan 与虚拟 MMS 通过，五张迷宫三版 GUI 均成功；整合版保持 Current Dynamic 的真实 GUI 成绩。团队仍需审查局部最短路对整场 Moves 的影响和极端退化，再决定正式比赛算法。
