# mms-c

## 当前项目：已接入 ERA213 Task 1

原始模板的 `Main.c`、`API.c`、`API.h`、README 和许可证已备份到 `original/`。当前 `Main.c` 使用相邻 `assignment-task1` 中的共享演示与二维数组地图，`API.c` 已补充通信错误检查和动作确认返回值。

在本目录运行 `make`，生成 `task1_starter`；运行 `make test` 进行自动化测试。MMS 配置使用本目录，Build Command 为 `make`，Run Command 为 `./task1_starter`。CLion 可直接打开本目录的 CMake 项目。

这是 Task 1 的地图与接口演示，读取起点后退出，不会自动探索完整迷宫。具体接入说明见项目根目录的 `Task1_接入与学习说明.md`。以下保留公共模板原有介绍，其中的贴墙算法说明对应 `original/Main.c`；旧截图里的编译命令也属于原版，当前使用上文的 `make` 命令。

Write a Micromouse maze-solving algorithm in C.

For use with [mackorone/mms](https://github.com/mackorone/mms), a Micromouse simulator.

## Setup

1. Clone this repository
1. [Download the Micromouse simulator](https://github.com/mackorone/mms#download)
1. Run the simulator and click the "+" button to configure a new algorithm
1. Enter the config for your algorithm (name, directory, build command, and run command)
1. Click the "Run" button

## Examples

Windows:

![](https://github.com/mackorone/mms-c/blob/master/config-windows.png)

Linux (Ubuntu):

![](https://github.com/mackorone/mms-c/blob/master/config-linux.png)


## Notes

- If you're using Windows, you may need to download and install [MinGW](http://mingw.org/wiki/Getting_Started)
- Communication with the simulator is done via stdin/stdout, use stderr to print output
- Descriptions of all available API methods can be found at [mackorone/mms#mouse-api](https://github.com/mackorone/mms#mouse-api)
- The example code is a simple left wall following algorithm
