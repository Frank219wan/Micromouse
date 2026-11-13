#ifndef MMS_STARTER_API_H
#define MMS_STARTER_API_H

/* 通信层不保存地图。组员执行动作时使用 mms_*，以同步 Maze 状态。
 * 读数接口：尺寸失败返回 -1；布尔读数为 1=true、0=false、-1=错误。
 * 通信错误不能当作“没有墙”，出错后停止本次运行。 */
int API_mazeWidth(void);
int API_mazeHeight(void);
int API_wallFront(void);
int API_wallRight(void);
int API_wallLeft(void);

/* 动作和显示接口：1=成功，0=失败。动作必须收到完整 ack 才成功。
 * 显示命令没有回复，成功仅代表已发送并刷新输出。 */
int API_moveForward(void);
int API_turnRight(void);
int API_turnLeft(void);
int API_setWall(int x, int y, char direction);
int API_clearWall(int x, int y, char direction);
int API_setColor(int x, int y, char color);
int API_clearColor(int x, int y);
int API_clearAllColor(void);
int API_setText(int x, int y, const char *text);
int API_clearText(int x, int y);
int API_clearAllText(void);

/* 保留模板的 Reset 原语；Task 1 尚未实现整次运行的 Reset 恢复。 */
int API_wasReset(void);
int API_ackReset(void);

#endif
