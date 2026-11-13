#ifndef TASK1_MMS_H
#define TASK1_MMS_H

#include "maze.h"

/* 所有 bool 返回值都要检查；false 后停止本次运行。
 * 通信失败时，模拟器的实际位置可能已经与地图记录不同。 */
bool mms_check_dimensions(void);
/* 读取前/左/右传感器，更新同一份 Maze，并显示当前格。 */
bool mms_sense(Maze *maze);
/* 收到 ack 才更新朝向；位置不变。 */
bool mms_turn_left(Maze *maze);
bool mms_turn_right(Maze *maze);
/* 前方必须已知为 OPEN；收到 ack 才更新位置并标记目标格已访问。
 * 成功后由调用者再次 mms_sense，读取新格子的墙。 */
bool mms_forward(Maze *maze);
/* 将地图信息显示到 MMS；显示本身不会替代内存中的地图记录。 */
bool mms_display_cell(const Maze *maze, int x, int y);

#endif
