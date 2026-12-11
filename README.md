# Micromouse

ERA213 Data Structure Assignment

- Member 1: Maze Representation
- Member 2: DFS + Stack
- Member 3: BFS + Queue

## Official submission: strict two-phase `submission/Main.c`

The version we submit is the single file [`submission/Main.c`](submission/Main.c). It was built from the course template `Main_PickDrop_Template_Student.c` and follows the lecturer's strict two-phase rule:

1. **DFS phase** (explicit Stack, Visited flags, physical backtracking). DFS stops only when one of these holds:
   - **Condition A:** every package has been collected in array order and the drop-off (15,15) has been discovered.
   - **Condition B:** every reachable cell has been explored.
2. **BFS phase** (FIFO Queue, fewest moves, then fewest turns) over known-OPEN edges only. The program never goes back to DFS.

Package coordinates come only from the `PACKAGES[]` array at the top of the file. The lecturer edits that array for each round. The program uses only the original mms-c `API.h`, writes simulator commands to stdout and writes its log and result line to stderr.

Build it in mms with the original mms-c `API.c`/`API.h` placed next to `Main.c`:

```sh
clang -std=c11 Main.c API.c -o strict_main   # Run Command: ./strict_main
```

Tests and raw results:

```sh
python3 submission/tests/run_submission_tests.py --api task1-maze/mms-c-master/original \
  --reference build/experiment_original --seeds 60 --csv submission/results/options_940.csv
```

This runs 11 edge cases plus 940 reference configurations of the submitted (optimised) Main.c through a virtual mms protocol simulator and checks rules and completion. Saved outputs in `submission/results/`: `options_940.csv` and `mms_gui_runs_v8.log` belong to the submitted version; `reference_940.csv`, `run_log.txt` and `mms_gui_runs.log` belong to the earlier fixed-order version (all three `DFS_*` switches at 0; reproduce with `--match-reference --set DFS_LAZY_END=0 --set DFS_STACK_SHORTCUT=0 --set DFS_TARGET_GUIDED=0`). Do not write new runs over `reference_940.csv`.

## Historical multi-file build (not the submission)

The multi-file build below (`Main.c`, `Mission.c`, `MazeDfs.c`, `PackageInput.c` plus `task1-maze/assignment-task1/`) is kept for the team's module tests. Its CMake `micromouse` target and the command below use **dynamic DFS/BFS switching (`-DMISSION_DYNAMIC=1`), which is deprecated**: the lecturer does not allow it. Compiling `Mission.c` without `MISSION_DYNAMIC` gives the strict two-phase behaviour that `submission/Main.c` reproduces. This build also reads packages from the command line and expects the repository's modified `API.h`.

```sh
clang -std=c11 -Wall -Wextra -Wpedantic -Werror -O2 \
  -DMAZE_DFS_STRATEGY=1 -DMISSION_DYNAMIC=1 -I. \
  -Itask1-maze/assignment-task1 -Itask1-maze/mms-c-master \
  task1-maze/mms-c-master/API.c task1-maze/assignment-task1/maze.c \
  task1-maze/assignment-task1/mms.c task1-maze/assignment-task1/task3_bfs.c \
  MazeDfs.c Mission.c PackageInput.c Main.c -o micromouse
```

For the module tests, configure CMake and run CTest:

```sh
cmake -S . -B build-full
cmake --build build-full
ctest --test-dir build-full --output-on-failure
```

See [full mission notes](docs/FullMission.md) (describes the deprecated dynamic mode), [historical Task 1/2 integration notes](docs/Task2.md), and [Member 3's BFS notes](task1-maze/assignment-task1/TASK3_BFS.md). The old Task 2 implementation under `tests/legacy/` remains for regression tests only.

## Member 1 input and MMS verification

See [Member 1 handoff](docs/member1/README.md) for validated package input,
shared-map interfaces, paired MMS fixtures, screenshots, and reproduction commands.
The existing coordinate arguments remain supported; `--check-input` verifies the
input without talking to MMS, and `--packages-file PATH` optionally reads ordered
`x y` lines. See [input details](docs/member1/INPUT.md).
