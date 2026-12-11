#!/bin/bash
# Fast in-process benchmark: build.sh VARIANT.c OUT  (then ./OUT cases.txt)
# Turns Main.c into a library (PACKAGES from the harness, main -> mouse_main)
# and links it with harness.c, which fakes the mms API and forks per case.
set -e
here=$(cd "$(dirname "$0")" && pwd)
api=${API_DIR:-$here/../../../task1-maze/mms-c-master/original}
src=$1; out=$2; tmp=$(mktemp -d)
sed -e 's/^static const Point PACKAGES\[\] = .*;$/typedef struct { int x, y; } HP_; extern HP_ H_PACK[];/' \
    -e 's/^static const int PACKAGE_COUNT = .*;$/extern int H_NPACK;\n#define PACKAGES ((const Point*)H_PACK)\n#define PACKAGE_COUNT H_NPACK/' \
    -e 's/^int main(void)$/int mouse_main(void)/' "$src" > "$tmp/v.c"
gcc -O2 -std=gnu11 -w -I"$api" -c "$tmp/v.c" -o "$tmp/v.o"
gcc -O2 -w -c "$here/harness.c" -o "$tmp/h.o"
gcc "$tmp/h.o" "$tmp/v.o" -o "$out"
