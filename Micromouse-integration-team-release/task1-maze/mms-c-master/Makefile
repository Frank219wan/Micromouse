CC = cc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror
PYTHON ?= python3
MAP_DIR = ../assignment-task1
COMMON = $(MAP_DIR)/demo.c $(MAP_DIR)/maze.c $(MAP_DIR)/mms.c API.c
HEADERS = $(MAP_DIR)/demo.h $(MAP_DIR)/maze.h $(MAP_DIR)/mms.h API.h

.PHONY: all test clean
all: task1_starter

task1_starter: Main.c $(COMMON) $(HEADERS)
	$(CC) $(CFLAGS) -I. -I$(MAP_DIR) Main.c $(COMMON) -o $@

test: task1_starter
	$(MAKE) -C $(MAP_DIR) test_maze test_motion
	$(MAP_DIR)/test_maze
	$(PYTHON) $(MAP_DIR)/tests/test_protocol.py ./task1_starter $(MAP_DIR)/test_motion

clean:
	rm -f task1_starter
