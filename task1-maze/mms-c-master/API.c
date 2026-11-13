#include "API.h"

#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUFFER_SIZE 64

/* stdout 只能发送协议命令；错误信息全部写入 stderr。 */
static int send_command(const char *format, ...) {
    va_list args;
    va_start(args, format);
    int result = vprintf(format, args);
    va_end(args);
    return result >= 0 && fflush(stdout) != EOF;
}

static int request(const char *command, char response[BUFFER_SIZE]) {
    if (!send_command("%s\n", command)) return 0;
    size_t length = 0;
    int ch; /* 必须用 int，才能区分普通字节和 EOF。 */
    while ((ch = fgetc(stdin)) != '\n') {
        if (ch == EOF) {
            fprintf(stderr, "MMS: incomplete response to %s\n", command);
            return 0;
        }
        if (ch == '\0' || length == BUFFER_SIZE - 1) {
            fprintf(stderr, "MMS: invalid or oversized response\n");
            return 0;
        }
        response[length++] = (char)ch;
    }
    /* 接受 LF/CRLF；不能把内部回车后面的错误内容直接截掉。 */
    if (length > 0 && response[length - 1] == '\r') --length;
    response[length] = '\0';
    if (strchr(response, '\r') != NULL) {
        fprintf(stderr, "MMS: invalid response line\n");
        return 0;
    }
    return 1;
}

static int get_integer(const char *command) {
    char response[BUFFER_SIZE];
    if (!request(command, response)) return -1;
    char *end;
    errno = 0;
    long value = strtol(response, &end, 10);
    if (errno == ERANGE || end == response || *end != '\0' ||
        value < 1 || value > INT_MAX) {
        fprintf(stderr, "MMS: invalid dimension response\n");
        return -1;
    }
    return (int)value;
}

static int get_boolean(const char *command) {
    char response[BUFFER_SIZE];
    if (!request(command, response)) return -1;
    if (strcmp(response, "true") == 0) return 1;
    if (strcmp(response, "false") == 0) return 0;
    fprintf(stderr, "MMS: invalid boolean response: %s\n", response);
    return -1;
}

static int get_ack(const char *command) {
    char response[BUFFER_SIZE];
    if (!request(command, response)) return 0;
    if (strcmp(response, "ack") == 0) return 1;
    fprintf(stderr, "MMS: %s returned %s; stop this run\n", command, response);
    return 0;
}

int API_mazeWidth(void) { return get_integer("mazeWidth"); }
int API_mazeHeight(void) { return get_integer("mazeHeight"); }
int API_wallFront(void) { return get_boolean("wallFront"); }
int API_wallRight(void) { return get_boolean("wallRight"); }
int API_wallLeft(void) { return get_boolean("wallLeft"); }
int API_moveForward(void) { return get_ack("moveForward"); }
int API_turnRight(void) { return get_ack("turnRight"); }
int API_turnLeft(void) { return get_ack("turnLeft"); }

int API_setWall(int x, int y, char direction) {
    return send_command("setWall %d %d %c\n", x, y, direction);
}
int API_clearWall(int x, int y, char direction) {
    return send_command("clearWall %d %d %c\n", x, y, direction);
}
int API_setColor(int x, int y, char color) {
    return send_command("setColor %d %d %c\n", x, y, color);
}
int API_clearColor(int x, int y) {
    return send_command("clearColor %d %d\n", x, y);
}
int API_clearAllColor(void) { return send_command("clearAllColor\n"); }
int API_setText(int x, int y, const char *text) {
    if (text == NULL || strchr(text, '\n') != NULL ||
        strchr(text, '\r') != NULL) return 0;
    return send_command("setText %d %d %s\n", x, y, text);
}
int API_clearText(int x, int y) {
    return send_command("clearText %d %d\n", x, y);
}
int API_clearAllText(void) { return send_command("clearAllText\n"); }
int API_wasReset(void) { return get_boolean("wasReset"); }
int API_ackReset(void) { return get_ack("ackReset"); }
