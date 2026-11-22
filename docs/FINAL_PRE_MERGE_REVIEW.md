# ERA213 Micromouse 最终三人整合版 Pre-Merge Review

审查日期：2026-11-22。范围仅限 `integration/final-dynamic-team` 独立 worktree；未 Commit、Push、修改 `main` 或原 Dynamic worktree。本报告中的“本轮”指 2026-11-22 的终端复测；此前的 15 次真实 MMS GUI 结果沿用已有验收记录，本轮 GUI **NOT RUN**。

## 1. Git 基线与三人贡献

审查时 HEAD=`ce2a07c6b71e0d9080f36849879eeddef56d2a48`。`MERGE_HEAD` 确有两行：Member 1 `5bdd6002b89bc37e655815cc9e0045e65cd6b458`、Member 3 `cc8208812959fa4792e24e04e4b59c0de19e7457`；`git ls-files -u` 无条目。将来获准提交后应形成 **三个父节点**（现 HEAD + 两个 MERGE_HEAD）的 Octopus Merge Commit，而非普通双亲 Merge。Member 2 原始 DFS 提交 `54da281` 已是 main 的祖先；Current Dynamic 的尚未提交源码已明确列入本 worktree 暂存差异，将作为整合提交的内容，不冒充两位队友的原始提交。

Member 1：`PackageInput.c/h`、`Main.c` 输入接线、16×16 `cells[y][x]` Maze/MMS 及输入与协议测试。Member 2：DFS Explicit Stack、Physical Backtracking、Frontier、Dynamic 调度、Stack 重建与包裹/计数同步。Member 3：FIFO Queue 最短路、等长最少 Turns 的 heading-aware 选择、详细路径/动作状态接口及 BFS 测试。正式 `micromouse` 仅有根目录 `Main.c` 一个入口，链接一份 Maze/MMS/API；历史 Demo 和嵌套副本未进入该目标。

## 2. CTest 20 → 16 的真实原因

两份 CMakeCache 的 `BUILD_TESTING=ON`、C 编译器均为 `/usr/bin/clang`；旧实验构建 `CMAKE_BUILD_TYPE=Release`，新构建为空。测试目标均显式 `-UNDEBUG`，所以关键 C 断言没有因 Release 消失。对两个构建目录执行 `ctest -N` 并逐行对照 CMake 注册项：

| 原实验 CTest | 新整合 CTest | 结论 |
| --- | --- | --- |
| `experiment_original_choice` | `original_choice` | 同一 `--self-test`，固定 NESW、Stack/回溯与失败断言保留 |
| `experiment_guided_choice` | `dynamic_choice` 的 `--self-test` | 同一 `check_choice()` / `maze_dfs_step()` 目标引导断言；测试直接调用 DFS step，不依赖 Dynamic Mission 调度 |
| `experiment_dynamic_choice` | `dynamic_choice` | 同一目标引导 DFS 选择断言，仍在当前正式策略上执行 |
| `experiment_dynamic_nesw_{choice,failures,reachability}` | 无 | 已否决的 Dynamic+NESW 候选，不是正式策略；原实验 worktree 保留其测试 |
| `experiment_dynamic_knowledge_{choice,failures,reachability}` | 无 | 已否决的 Knowledge 候选；原实验 worktree 保留其测试 |
| `dynamic_failures`、`dynamic_reachability`、`dynamic_multiswitch`、`branching_package_configuration` | 同名四项 | 仍注册并运行；新增真实 BFS action failure 断言 |
| `maze`、`dfs_legacy`、`maze_dfs`、`task3_bfs`、`full_mission`、`protocol_task1`、`protocol_integration` | 同名七项 | 仍注册并运行 |
| 无 | `bfs_oracle`、`member1_input`、`member1_display` | 新增三项：独立最短 Moves/Turns oracle、输入解析、真实协议显示 |

旧 20 项减去 6 项被否决策略、再减去 1 项单独 Guided 目标、加上 3 项新增测试，得到 16 项。`guided_choice` 的**断言仍由当前 `dynamic_choice` 直接执行**；没有把“测试数量减少”当成覆盖证明。`test_motion` 和 Task 1 Demo 是 `protocol_task1` 的被测可执行目标，未曾单独注册；离线 `.num` 检查器与批量性能驱动属于按需工具，不冒充 CTest。正式策略的 Stack、Frontier 完整性、零长度 BFS、局部/全局耗尽、包裹、动作失败、Maze sensor、协议和 BFS Queue/heading 路线均保留覆盖。未恢复被否决算法，也未删除或放宽断言。

## 3. `random-93022-shuffle` +40 Moves 取证

用两版各自的虚拟 MMS 测试驱动重新生成同一迷宫，SHA256 均为 `6a4a13dc8b6f4f9e5a1746fa78f2b170e10d2d91433258e996908f52e4b0b150`；离线 oracle 确认 256/256 格可达、墙壁对称、十个包裹及 `(15,15)` 均可达。包裹顺序为 `(10,9)→(11,9)→(8,9)→(1,9)→(10,2)→(1,0)→(8,15)→(14,8)→(13,3)→(2,14)`。两版起点 `(0,0)`、朝 North、无人工上限（`SIZE_MAX`）、同一隐藏墙壁生成器；算法只能读运行时传感器。整合版 `756 Moves/515 Turns`，Current `716/495`，均完成 10/10、到 `(15,15)`；测试驱动逐步核对真实动作、包裹顺序、坐标和内部计数。

动作级 Trace 首次差异在第 **65** 次 forward：之前 64 次动作完全相同。两版 BFS 均从 `(8,9)` 朝 West 出发，经 11 Moves 到 `(1,9)`；Current 末两步 `(2,8)→(2,9)→(1,9)`，8 Turns；整合版走 `(2,8)→(1,8)→(1,9)`，7 Turns。整合版提前踏入新格 `(1,8)`，该次导航后已访问格 **46→47**、Frontier **15→14**、已知 OPEN 边 **64→65**；Current 对应数值保持 46、15、64。两版 BFS 后 Stack 顶均为真实 `(1,9)` 且 size=1。第 67 步 Current DFS 进入 `(1,8)`，整合版 DFS 则进入 `(1,10)`；其后 Frontier 顺序与 BFS 调用不同。

按目标阶段拆分：前四包裹的阶段总 Moves 仍相同；第 5 包裹阶段 Current `112 DFS + 2 BFS = 114`，整合版 `110 DFS + 4 BFS = 114`。到第 9 包裹阶段 Current `231 DFS + 93 BFS = 324`，整合版 `237 DFS + 127 BFS = 364`，恰多 40；全场净差为 **DFS +4、BFS +36**，非重复计数。整合版 BFS 路由 24 次、Current 22 次。每次 BFS 的实际路径、起点/heading、目标、路径 Moves/Turns、新进入格、Stack/visited/Frontier 前后状态见 [Current 路由](data/team-integration/premerge-current-bfs-routes.csv)与[整合版路由](data/team-integration/premerge-integrated-bfs-routes.csv)；原始运行时快照与动作 Trace 也保存在同目录。成功的 `task3_go_to_status()` 一次规划后按该路径执行，因此这些成功段的执行路径就是该次规划路径。最后一次到达任务终点会立即返回，不再触发 DFS checkpoint，其“after”字段有意留空。

判定为 **A：局部等长 BFS 路径选择改变了后续在线探索**。本例没有证据支持状态接口 Bug、Dynamic 调度 Bug、输入差异或计数错误。新 BFS 在第 56–66 步确实少转一次，且路径同为最短 11 Moves；但课程的整场计分先比较 Moves，故这是实际退化，不应表述为无条件优化。本轮没有为此特定种子硬编码 Tie-break；Member 3 的 BFS 保留最少 Moves / 等长最少 Turns 性质，团队应审核是否接受下述总体取舍。

## 4. 无人工 Move Limit 的完整配对回归

本轮重新执行三版 × 旧随机种子 93001–93025 × 15 包裹配置、新冻结种子 94001–94025 × 15 配置，以及固定结构 55 配置，共 **805 个逐场配对条件**；随机部分是 50 张独立迷宫，15 配置/张有相关性，不能称为 750 张独立迷宫。`cap=18446744073709551615` 即此平台 `SIZE_MAX`，不是比赛限制；三个程序使用相同迷宫生成器、包裹顺序和传感器桩，逐行核对 `maze/packages/package_coordinates/cap`。九份本轮原始 CSV 在 [data/team-integration](data/team-integration/) 的 `premerge-unlimited-*.csv`，未删除既有 4096 实验 CSV。

| 数据集 / 算法 | 完成 | Avg Moves | Median | P95 | P99 | Max | Avg Turns |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 旧 375 Original | 375 | 544.29 | 590 | 714 | 760 | 808 | 367.31 |
| 旧 375 Current | 375 | 359.75 | 378 | 592 | 664 | 716 | 242.55 |
| 旧 375 Integrated | 375 | **359.55** | 378 | **590** | 664 | 756 | **240.80** |
| 新 375 Original | 375 | 555.58 | 596 | 712 | 786 | 858 | 372.89 |
| 新 375 Current | 375 | 365.39 | 396 | 596 | 658 | 732 | 248.29 |
| 新 375 Integrated | 375 | **365.20** | **394** | 596 | 658 | 734 | **247.14** |
| 固定 55 Original | 55 | 292.04 | 226 | 670 | 710 | 710 | 135.71 |
| 固定 55 Current | 55 | 182.76 | 112 | 502 | 554 | 554 | 83.60 |
| 固定 55 Integrated | 55 | **182.58** | 112 | **500** | **550** | 550 | **82.22** |

整合版对 Current：旧集 Moves **5 胜/359 平/11 负**，新集 **5/354/16**，固定 **4/51/0**，合计 **14 胜/764 平/27 负**；相同 Moves 而 Turns 更少的旧/新集场次为 149/106。27 场 Moves 退化幅度：**+2×25、+6×1、+40×1**；整体 Moves **-156**、Turns **-1166**。因此平均略好、完成率相同、但存在真实整场退化。正式比赛没有 Move Limit，故未把 400 Move 内完成率作为硬门槛；未知比赛迷宫的耗时和极端表现仍是风险。此前五张迷宫的 **15/15 真实 GUI** 结果见[最终整合报告](FINAL_TEAM_INTEGRATION_REPORT.md)，本轮没有重新运行 GUI。

## 5. 63 个原暂存文件与新增审查材料

原暂存区 63 文件：正式源码/构建与 README；Task 1/2/3/协议及输入测试；Member 1 文档、Demo 输入和 GUI/协议证据；既有性能 CSV、Trace 与验收报告。本轮仅增添已核对的测试驱动、离线 Trace 分析器、复现迷宫、运行时证据、九份无上限 CSV 和本报告；当前暂存区共 **79 文件，约 3.20 MB**，工作树无未暂存或未跟踪文件。`git diff --cached --check` 通过、无未解决索引项；对 79 个暂存 Blob 扫描未发现 GitHub Token、AWS Key、私钥或构建可执行文件。`build-final/`、`build-sanitized/` 被忽略，未列入暂存。`Micromouse-integration-team-release/` 是 main 历史中已有的 59 个跟踪文件，并非这 63 个原暂存文件新引入；`duplicate-audit.json` 分类为 50 identical、6 different、3 nested-only。本轮不删除，建议另开独立目录清理 PR。

建议正式提交：所有正式源码、构建文件、必需测试、README、核心整合/Pre-Merge 报告；九份无上限原始 CSV、两份 BFS 路由表、运行时 checkpoint 与离线复现迷宫可作为可审查性能证据。已有 Member 1 的 PNG/JSON 和原 4096 CSV/Trace 属于有来源的团队证据，不是构建产物；**可在团队审核时决定是否归档到单独证据提交**，目前没有擅自从进行中的 Merge 暂存区移除。冗余的本轮动作 Trace 与已暂存的 `prior-93022-*-trace.csv` 字节相同，已移至忽略的本地构建目录保留，不建议重复提交。未发现必须排除的密钥、临时二进制或 CMake 构建目录。

## 6. 三人接口与 Bug 审查

- **Member 1**：`PackageInput` 支持命令行有序坐标、`--packages-file`、`--check-input`，默认 `SIZE_MAX`；非法输入在第一条 MMS 命令前退出，stdout 为空。正式 `Main.c` 调用 Dynamic Mission，摘要使用 `dynamic_dfs_moves/turns`，避免阶段累计重复报告。2/4/6/8/10 与边界、文件错误均有测试。未发现新关键 Bug。
- **Member 2**：DFS 使用单一共享 `Maze`、显式 Stack 和真实回溯；BFS 切换后从已确认坐标重建 Stack，保留 `cells[y][x].visited`。50 张隐藏随机迷宫的可达性审计、Frontier 多格重访、多次 DFS/BFS 切换、零长度 BFS、耗尽状态及 Move Limit 测试通过。无隐藏墙壁读取。未发现新关键 Bug。
- **Member 3**：FIFO Queue 求最少 Moves，heading-state 动态规划只在最短层之间选最少 Turns；独立 Bellman-Ford oracle 3,840 次比较通过。UNKNOWN/WALL 不通行，BFS 不覆盖实际 `visited`。Dynamic 现在区分 NO_KNOWN_ROUTE、ACTION_FAILED、MOVE_LIMIT；失败后位置和计数一致。保留原 bool API。+40 属在线探索取舍而非已证实的 BFS 正确性 Bug。本轮未改 BFS 内核。

本轮唯一源码改动是测试驱动加了按环境变量启用的 checkpoint 输出，用于记录运行时**已发现**地图、Stack、Frontier；未改生产算法和任一成员原 worktree。新增 `analyze_premerge_bfs_trace.py` 只离线分析已确认动作，正式机器人不会读取 `.num`。一次误用 zsh 只读变量 `status` 使手工 `--check-input` 包装命令退出 1；换用 `task_exit` 后同一正式二进制退出 0、stdout 0 字节、stderr 包裹顺序正确，属于验证脚本错误，不是程序 Bug。

## 7. 构建、测试与安全提交步骤

- 手工 Apple Clang `-std=c11 -Wall -Wextra -Wpedantic -Werror -O2` 完整正式源码编译 **PASS**。
- 普通 CMake Build **PASS**；CTest **16/16 PASS**，含 Task 1 协议、Member 1 输入、DFS、BFS oracle、Dynamic、完整 Mission 与 MMS 协议整合。本机 `cmake` 未在 shell PATH 中，本轮使用 CLion 内的 `/Applications/CLion.app/Contents/bin/cmake/mac/aarch64/bin/cmake` 和同目录 `ctest` 复测。
- 独立 `-fsanitize=address,undefined -fno-omit-frame-pointer` CMake Build **PASS**；CTest **16/16 PASS**。未将编译成功冒充测试通过。
- 两个随机集与固定集三版无上限虚拟 MMS 共 2,415 次任务运行、均完成；`random-93022-shuffle` 额外动作级复现、路径 Turn 之和分别等于程序 BFS Turns 208/222。
- 本轮 GUI **NOT RUN**；上一轮 15/15 GUI 的证据独立标识。
- `git diff --check`、`git diff --cached --check` 均通过；无 unmerged entries。最终暂存清单与敏感文件扫描已复核。

**建议结论：READY TO COMMIT。** 关键正确性、严格构建、Sanitizer、无上限配对与既有真实 GUI 均通过；+40 属已解释、保留在报告中的非单调在线策略风险，不是未经解决的接口故障。提交前由 Team Leader 审核本报告及全部 79 个暂存文件；若同意，在当前 worktree 再确认 HEAD=`ce2a07c`、MERGE_HEAD 两行、`git ls-files -u` 为空、`git diff --cached --check` 通过，然后**单独授权**本地 `git commit -m "Integrate final dynamic mission with member input and oriented BFS"`。提交后应通过 `git rev-list --parents -n 1 HEAD` 验证三个父提交，检查成员原始提交均为祖先、工作区干净；Push/PR/合入 main 需要另行授权。本轮停止在提交之前。
