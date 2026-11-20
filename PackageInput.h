#ifndef MICROMOUSE_PACKAGE_INPUT_H
#define MICROMOUSE_PACKAGE_INPUT_H

#include "maze.h"
#include <stdio.h>

#define PACKAGE_INPUT_CAPACITY (MAZE_SIZE * MAZE_SIZE)

/* 按输入顺序保存坐标；这不是地图，也不会读 MMS 的 stdin。 */
typedef struct {
    Position packages[PACKAGE_INPUT_CAPACITY];
    size_t package_count;
    size_t max_moves;
    bool check_only;
    const char *file_path; /* NULL 表示直接使用命令行坐标。 */
} PackageInput;

/* 成功才写入 out；错误写 stderr，并在任何 MMS 通信之前返回。 */
bool package_input_parse(int argc, char *const argv[], PackageInput *out);
void package_input_print(const PackageInput *input, FILE *stream);

#endif
