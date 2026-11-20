#include "PackageInput.h"

#include <errno.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* 只接受十进制数字，不接受负号、空白或尾随垃圾。 */
static bool decimal(const char *text, size_t maximum, size_t *out) {
    if (text == NULL || *text == '\0') return false;
    for (const char *p = text; *p; ++p)
        if (*p < '0' || *p > '9') return false;
    char *end;
    errno = 0;
    unsigned long long value = strtoull(text, &end, 10);
    if (errno != 0 || *end != '\0' || value > maximum) return false;
    *out = (size_t)value;
    return true;
}

static bool append(PackageInput *input, const char *x, const char *y) {
    size_t px, py;
    if (input->package_count == PACKAGE_INPUT_CAPACITY ||
        !decimal(x, MAZE_SIZE - 1, &px) ||
        !decimal(y, MAZE_SIZE - 1, &py)) return false;
    input->packages[input->package_count++] = (Position){(int)px, (int)py};
    return true;
}

static bool read_file(PackageInput *input) {
    FILE *file = fopen(input->file_path, "r");
    if (file == NULL) {
        fprintf(stderr, "Cannot open packages file: %s\n", input->file_path);
        return false;
    }
    char line[256];
    size_t number = 0;
    bool ok = true;
    int ch;
    while ((ch = fgetc(file)) != EOF) {
        ++number;
        size_t length = 0;
        do {
            if (ch == '\0' || length == sizeof(line) - 1) {
                ok = false;
                break;
            }
            line[length++] = (char)ch;
            if (ch == '\n') break;
            ch = fgetc(file);
        } while (ch != EOF);
        if (!ok) break;
        line[length] = '\0';
        char *comment = strchr(line, '#');
        if (comment != NULL) *comment = '\0';
        char *x = strtok(line, " \t\r\n");
        if (x == NULL) continue;
        char *y = strtok(NULL, " \t\r\n");
        char *extra = strtok(NULL, " \t\r\n");
        if (y == NULL || extra != NULL || !append(input, x, y)) {
            ok = false;
            break;
        }
    }
    if (ferror(file)) ok = false;
    if (fclose(file) != 0) ok = false;
    if (!ok) fprintf(stderr, "Invalid packages file near line %zu\n", number);
    return ok;
}

bool package_input_parse(int argc, char *const argv[], PackageInput *out) {
    if (argc < 1 || argv == NULL || out == NULL) return false;
    PackageInput input = {.max_moves = SIZE_MAX};
    bool has_limit = false;
    int i = 1;
    for (; i < argc && strncmp(argv[i], "--", 2) == 0; ++i) {
        if (strcmp(argv[i], "--check-input") == 0 && !input.check_only) {
            input.check_only = true;
        } else if (strcmp(argv[i], "--max-moves") == 0 && !has_limit) {
            if (++i == argc || !decimal(argv[i], SIZE_MAX, &input.max_moves))
                goto invalid;
            has_limit = true;
        } else if (strcmp(argv[i], "--packages-file") == 0 && input.file_path == NULL) {
            if (++i == argc || argv[i][0] == '\0') goto invalid;
            input.file_path = argv[i];
        } else goto invalid;
    }
    if (input.file_path != NULL) {
        if (i != argc || !read_file(&input)) goto invalid;
    } else {
        if ((argc - i) % 2 != 0) goto invalid;
        for (; i < argc; i += 2)
            if (!append(&input, argv[i], argv[i + 1])) goto invalid;
    }
    *out = input;
    return true;
invalid:
    fprintf(stderr, "Usage: micromouse [--check-input] [--max-moves N] "
                    "[x y ... | --packages-file PATH]\n"
                    "Options precede coordinates; each coordinate is 0..15.\n");
    return false;
}

void package_input_print(const PackageInput *input, FILE *stream) {
    if (input == NULL || stream == NULL) return;
    fprintf(stream, "Input source=%s packages=%zu max_moves=%zu\n",
            input->file_path != NULL ? "file" : "arguments",
            input->package_count, input->max_moves);
    for (size_t i = 0; i < input->package_count; ++i)
        fprintf(stream, "Package[%zu]=(%d,%d)\n", i,
                input->packages[i].x, input->packages[i].y);
}
