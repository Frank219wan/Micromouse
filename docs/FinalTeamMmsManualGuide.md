# 最终三人整合版：MMS 手工验收

本指南给出三版真实 GUI 复测步骤。2026-11-21 已按本指南的五张迷宫和有序包裹配置完成 **15/15** 次真实 MMS 运行；记录见 [最终整合报告](FINAL_TEAM_INTEGRATION_REPORT.md)和 [原始 GUI 矩阵](data/team-integration/fixed-gui-config-real.csv)。三版均不设置 `--max-moves`，符合老师确认的正式规则。

## 准备

在 Mac Terminal 先构建两份工作目录：

```sh
cd "/Users/wansiyu/Desktop/Data Structure/Assignment/Micromouse-dynamic-experiment"
/Applications/CLion.app/Contents/bin/cmake/mac/aarch64/bin/cmake --build build-dynamic --target micromouse micromouse_dynamic
cd "/Users/wansiyu/Desktop/Data Structure/Assignment/Micromouse-final-team-integration"
/Applications/CLion.app/Contents/bin/cmake/mac/aarch64/bin/cmake --build build-final --target micromouse
```

若 `complex-branches.num` 或 `random-71008.num` 不在 `build-final/gui-mazes/`，先在最终整合目录执行：

```sh
mkdir -p build-final/gui-mazes
build-final/experiment_dynamic --dump-maze complex-branches tests/mazes > build-final/gui-mazes/complex-branches.num
build-final/experiment_dynamic --dump-maze random-71008 tests/mazes > build-final/gui-mazes/random-71008.num
```

预期 SHA256 分别是 `cb7f199d20daa5aab27902cb01ccf1497dfb9345ad7d78bdf5c639c7e7444c2f`、`350325d7316d5791a90eef313fb050b328945a2f4eb541066a4ffd856db633e7`。可用 `shasum -a 256 build-final/gui-mazes/*.num` 核对。五张迷宫与下列包裹均已用离线 oracle 检查可达；**算法本身不会读取这些完整迷宫文件**。

## MMS 中创建三种 Mouse 配置

1. 打开 `/Applications/mms.app`。在右侧 Mouse 配置中新建或编辑三个配置，名称分别为 Original、Current Dynamic、Integrated Dynamic。
2. Original 和 Current Dynamic 的 **Directory** 均填 `/Users/wansiyu/Desktop/Data Structure/Assignment/Micromouse-dynamic-experiment`。Integrated Dynamic 的 **Directory** 填 `/Users/wansiyu/Desktop/Data Structure/Assignment/Micromouse-final-team-integration`。
3. 三个配置的 **Build Command** 均可填 `/Applications/CLion.app/Contents/bin/cmake/mac/aarch64/bin/cmake --build build-dynamic --target micromouse`、`/Applications/CLion.app/Contents/bin/cmake/mac/aarch64/bin/cmake --build build-dynamic --target micromouse_dynamic`、`/Applications/CLion.app/Contents/bin/cmake/mac/aarch64/bin/cmake --build build-final --target micromouse`，依上述名称一一对应。
4. 每场先在 Maze 中加载下面的文件；切换 Mouse 配置后将对应 **Run Command** 填为下表中的「前缀 + 参数」，点击 Build，再点击 Run。每一版的包裹顺序必须完全相同。

| 场景 | Maze 绝对路径 | 有序包裹参数 |
| --- | --- | --- |
| Blank 2 | MMS 内置 `:/resources/mazes/blank.num` | `1 0 0 1` |
| Branching 6 | `/Users/wansiyu/Desktop/Data Structure/Assignment/Micromouse-final-team-integration/tests/mazes/branching.num` | `1 1 0 2 4 2 0 1 10 2 15 1` |
| Complex Branches 8 | `/Users/wansiyu/Desktop/Data Structure/Assignment/Micromouse-final-team-integration/build-final/gui-mazes/complex-branches.num` | `15 15 15 8 14 6 15 2 15 0 12 1 10 1 4 5` |
| Long Dead End 10 | `/Users/wansiyu/Desktop/Data Structure/Assignment/Micromouse-final-team-integration/tests/mazes/long-dead-end.num` | `1 0 0 1 2 0 0 2 3 0 0 3 4 0 0 4 5 0 0 5` |
| random-71008 2 | `/Users/wansiyu/Desktop/Data Structure/Assignment/Micromouse-final-team-integration/build-final/gui-mazes/random-71008.num` | `15 0 13 13` |

本轮 GUI 实际载入的 Branching、Long Dead End 文件位于 `Micromouse-team-release/tests/mazes/`，与上表新 worktree 对应文件的 SHA256 分别一致；Complex、random-71008 实际载入 `/private/tmp/era213-*.num`，也与上表新 worktree 生成文件的 SHA256 一致。Blank 三版均使用同一个 MMS 内置资源。组员复测可直接用上表路径，不必复制旧 worktree 文件。

Run Command 前缀按 Mouse 版本选择：

```text
Original:           ./build-dynamic/micromouse
Current Dynamic:    ./build-dynamic/micromouse_dynamic
Integrated Dynamic: ./build-final/micromouse
```

例如 random-71008 的 Integrated Dynamic 完整 Run Command：

```sh
./build-final/micromouse 15 0 13 13
```

每次运行后，在 Run Output 保存最后一行 `Mission status=...`，并切到 Stats，记录 **Total Distance、Total Turns、Current Run Distance、Current Run Turns** 的运行前后值。记录 Maze 文件、Mouse 名称、Build Output、Run Command、包裹数量、完成状态、程序 Moves/Turns、最终坐标。完成必须是 `complete=1`、包裹 N/N 且 `position=(15,15)`。MMS 的 Distance 单位曾与程序的成功前进一步数不同，请保留 Stats 原始数值，不直接把它写成程序 Moves。

本轮的五场三版对照已在真实 mms.app 完成。不要将 `experiment_original` 或 `experiment_dynamic` 目标填进 MMS：它们是虚拟测试驱动，会在 GUI 中启动失败。正式可用目标是旧实验目录的 `micromouse`、`micromouse_dynamic`，以及新整合目录的 `micromouse`。若组员重新运行，请另存这次的 Run Output 与 Stats，避免覆盖或混淆 2026-11-21 的验收记录。
