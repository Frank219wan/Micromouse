CC = cc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror
PYTHON ?= python3
API_DIR = ../mms-c-master
INCLUDES = -I. -I$(API_DIR)
COMMON = maze.c mms.c task3_bfs.c $(API_DIR)/API.c
HEADERS = maze.h mms.h task3_bfs.h $(API_DIR)/API.h

.PHONY: all test clean
all: task1_demo

task1_demo: main.c demo.c demo.h $(COMMON) $(HEADERS)
	$(CC) $(CFLAGS) $(INCLUDES) main.c demo.c $(COMMON) -o $@

test_maze: tests/test_maze.c maze.c maze.h
	$(CC) $(CFLAGS) -I. tests/test_maze.c maze.c -o $@

test_motion: tests/motion_driver.c $(COMMON) $(HEADERS)
	$(CC) $(CFLAGS) $(INCLUDES) tests/motion_driver.c $(COMMON) -o $@

test: task1_demo test_maze test_motion
	./test_maze
	$(PYTHON) tests/test_protocol.py ./task1_demo ./test_motion

clean:
	rm -f task1_demo test_maze test_motion
