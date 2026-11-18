# 在其他电脑上运行 Task 1

先取得老师指定的 MMS 应用。本文件夹只包含算法源码，不包含模拟器本身。

1. 进入 mms-c-master，执行 make，生成 task1_starter。
2. 打开 MMS，点击 Mouse 旁的加号。
3. Name 填 Task1 Starter；Directory 选择本副本的 mms-c-master 文件夹；Build Command 填 make；Run Command 填 ./task1_starter。
4. 选择 16 × 16 迷宫，起点 (0,0) 朝北，点击 Build，再点击 Run。
5. 查看 Run Output。blank.num 起点应有两个邻居 (0,1)、(1,0)；example1.num 只有 (0,1)；example2.num 只有 (1,0)。程序读完起点后退出，不会自动走完整迷宫。

动作验证另建配置：Directory 选择 assignment-task1，Build Command 填 make test_motion，Run Command 填 ./test_motion。仅在 blank.num 中验证固定路线，预期到达 (1,1) 朝北并输出 PASS。

COMPLETE 只表示进程成功结束，不代表完成包裹任务。运行中的 Reset 尚未支持；需要重新点击 Run 启动新的算法进程。

以上命令对应 macOS/Linux；Windows 用户需按本机 C 工具链调整可执行文件名和运行命令。
