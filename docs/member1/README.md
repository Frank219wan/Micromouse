# Member 1：地图、MMS 与包裹输入交接

基线：GitHub main `ce2a07c6b71e0d9080f36849879eeddef56d2a48`。本目录是 Member 1 的开发/验收材料，不是最终 Word 报告或 PPT。只改输入适配、测试和交接材料；DFS、BFS、Mission 调度保持基线实现。

## 先看三个入口

- [坐标输入验证](INPUT.md)：MMS 界面怎样把包裹顺序传进 C。
- [地图与接口讲解](MAP.md)：变量存在哪里、什么时候改变、组员怎样调用。
- [复现与验收](VERIFICATION.md)：Build/Run、地图和参数配对、真实截图与测试限制。

## 源码改动

| 文件 | 作用 |
|---|---|
| `PackageInput.h` / `PackageInput.c` | 将命令行或可选文件中的坐标解析为 `Position packages[]`、`package_count` 和 `max_moves`；不读 MMS stdin |
| `Main.c` | 调用输入模块，打印实际收到的顺序；`--check-input` 时直接退出；正常模式传给原有 `mission_init` |
| `CMakeLists.txt` | 编译输入模块，加入输入和显示协议测试 |
| `tests/test_package_input.py` | 顺序、2/4/6/8/10/256 包裹、非法格式、容量、文件路径、stdout 隔离 |
| `tests/test_member1_display.py` | 从真实 .num 文件生成独立传感器回复；逐条核对墙显示命令、动作、访问颜色和最终位置 |
| `tests/mazes/blank.num`、`examples/member1/` | 空白地图及五套有明确配对关系的练习输入 |

已有 `maze.c/.h`、`mms.c/.h`、`API.c/.h` 经检查和回归无需修改。收到 `ack` 后更新位置、拒绝 UNKNOWN、共享墙同步等逻辑已在现有实现中完成，不为增加改动量重写它们。

## 重复目录审计（独立清理事项）

`Micromouse-integration-team-release/` 有 59 个文件：50 个与根目录同路径完全一致，6 个内容不同，3 个仅存在于副本。逐项 SHA256 和比较结果见 [duplicate-audit.json](duplicate-audit.json)。因此不能简单称它为“完全一样的副本”并直接删除。

本分支保留原目录；源基线快照也保留在本机 `Micromouse-main-20261119`。下一步由 Member 2 审核这份审计清单，在单独清理 PR 中决定归档/删除，不与输入接口修改混在一起。

## 仍需团队完成

- 在另外两位组员的实际电脑上执行复现命令；本次只实测本机 macOS，不能声称已经跨电脑验收。
- 本分支的 `Main.c` 输入变更需 Member 2 review；不改动态调度或 DFS/BFS 优化。
- Move Limit 当前按成功前进次数计数；比赛是否计转向仍由老师/组长确认。
- 运行中 Reset 恢复仍未实现，重置后重新启动 Run。
- 未修改或提交最终 Word/PPT；理解源码和遵守课程实际生效的提交要求由学生确认。
