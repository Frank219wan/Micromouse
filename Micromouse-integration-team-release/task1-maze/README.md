# ERA213 Task 1 — Maze Representation

整合版说明：本目录保留独立 Task 1 演示。完整程序入口和构建配置在上一级目录，正式目标为 `micromouse`；完整任务配置见 [整合版 README](../README.md)。DFS/BFS 交接共用 `MissionState.maze`，不要重新初始化地图。下文的演示构建命令仅针对本子目录。

这是独立的 Task 1 地图模块，复用已有二维数组实现并接入 mms-c starter。地图探索与路径选择由组员的 DFS/BFS 模块接入；本目录不包含完整配送程序。

## 编译和测试

需要 C11 编译器、Make 和 Python 3。在本目录下执行：

```sh
make -C mms-c-master test
```

也可在 CLion 中打开本目录的 CMakeLists.txt。CMake 提供 task1_starter、task1_demo、test_maze、test_motion 目标，CTest 提供地图及协议测试。若使用命令行 CMake：

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## 文件结构

- assignment-task1/maze.h、maze.c：二维数组地图、状态更新与查询。
- assignment-task1/mms.h、mms.c：动作确认后更新地图。
- mms-c-master/API.h、API.c：MMS 通信接口与错误检查。
- mms-c-master/Main.c：Starter 主入口。
- assignment-task1/demo.c：共享的最小演示与组员接入点。
- mms-c-master/original/：原版模板备份和来源许可证。

保留两个相邻目录；整合组员主程序时只编译一个 main。不要递归编译 original/ 中的旧示例。组员执行动作使用 mms_*，不要直接调用 API_moveForward/API_turn*，以免漏掉地图状态更新。

## MMS

MMS 应用需要另外安装，本目录不包含模拟器、Qt SDK 或编译出的二进制。运行配置见 MMS_使用说明.md；Task1_接入与学习说明.md 解释数据结构和组员接口。

## 验证范围

源工作目录中，严格 C11 编译、地图测试、21 个模拟通信场景、CMake Release 构建与三项 CTest 已通过。真实 MMS 已验证 blank/example1/example2 的起点信息，以及 blank 中固定路线的前进、转向与状态同步。

尚未验证完整 DFS/BFS 和包裹流程；不支持运行中的 Reset。起点演示读取信息后退出是预期行为。请遵守课程关于参考材料与提交的要求，保留第三方模板的许可证和署名。
