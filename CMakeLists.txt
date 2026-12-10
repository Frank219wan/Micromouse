cmake_minimum_required(VERSION 3.16)
project(Micromouse C)
include(CTest)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

set(TASK1_DIR ${CMAKE_CURRENT_SOURCE_DIR}/task1-maze/assignment-task1)
set(API_DIR ${CMAKE_CURRENT_SOURCE_DIR}/task1-maze/mms-c-master)

add_library(task1_map STATIC ${TASK1_DIR}/maze.c ${TASK1_DIR}/mms.c ${API_DIR}/API.c)
target_include_directories(task1_map PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
                                     ${TASK1_DIR} ${API_DIR})

# Historical multi-file entry point, kept for the team's module tests.
# NOTE: this target uses deprecated dynamic DFS/BFS switching (MISSION_DYNAMIC=1),
# which the lecturer does not allow. The official competition submission is the
# single file submission/Main.c (strict two-phase DFS -> BFS); see README.md.
# No Task 1 demo or old starter main is linked.
add_executable(micromouse Main.c PackageInput.c MazeDfs.c Mission.c ${TASK1_DIR}/task3_bfs.c)
target_compile_definitions(micromouse PRIVATE MAZE_DFS_STRATEGY=1 MISSION_DYNAMIC=1)
target_link_libraries(micromouse PRIVATE task1_map)

if(BUILD_TESTING)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    add_executable(experiment_dynamic tests/dfs_experiment_driver.c
        Mission.c MazeDfs.c ${TASK1_DIR}/task3_bfs.c
        ${TASK1_DIR}/maze.c ${TASK1_DIR}/mms.c)
    target_include_directories(experiment_dynamic PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR} ${TASK1_DIR} ${API_DIR})
    target_compile_options(experiment_dynamic PRIVATE -UNDEBUG)
    target_compile_definitions(experiment_dynamic PRIVATE
        MAZE_DFS_STRATEGY=1 MISSION_DYNAMIC=1 EXPERIMENT_DIAGNOSTICS=1)
    add_executable(experiment_original tests/dfs_experiment_driver.c
        Mission.c MazeDfs.c ${TASK1_DIR}/task3_bfs.c
        ${TASK1_DIR}/maze.c ${TASK1_DIR}/mms.c)
    target_include_directories(experiment_original PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR} ${TASK1_DIR} ${API_DIR})
    target_compile_options(experiment_original PRIVATE -UNDEBUG)
    target_compile_definitions(experiment_original PRIVATE EXPERIMENT_DIAGNOSTICS=1)
    add_test(NAME original_choice COMMAND experiment_original --self-test)
    add_test(NAME dynamic_choice COMMAND experiment_dynamic --self-test)
    add_test(NAME dynamic_failures COMMAND experiment_dynamic --mission-self-test)
    add_test(NAME dynamic_reachability COMMAND experiment_dynamic --reachability-audit)
    add_test(NAME dynamic_multiswitch
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_dynamic_multiswitch.py
            $<TARGET_FILE:experiment_dynamic> ${CMAKE_CURRENT_SOURCE_DIR}/tests/mazes)
    add_test(NAME branching_package_configuration
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_branching_configuration.py
            $<TARGET_FILE:experiment_original> $<TARGET_FILE:experiment_dynamic>
            ${CMAKE_CURRENT_SOURCE_DIR}/tests/mazes/branching.num)
    add_executable(test_maze ${TASK1_DIR}/tests/test_maze.c)
    target_link_libraries(test_maze PRIVATE task1_map)
    add_executable(test_motion ${TASK1_DIR}/tests/motion_driver.c)
    target_link_libraries(test_motion PRIVATE task1_map)
    add_executable(test_task1_demo ${TASK1_DIR}/main.c ${TASK1_DIR}/demo.c)
    target_link_libraries(test_task1_demo PRIVATE task1_map)
    add_executable(test_dfs_legacy tests/legacy/Dfs.c tests/test_dfs.c)
    target_include_directories(test_dfs_legacy PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests/legacy)
    add_executable(test_maze_dfs MazeDfs.c ${TASK1_DIR}/maze.c ${TASK1_DIR}/mms.c
                                 tests/test_maze_dfs.c)
    target_include_directories(test_maze_dfs PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
                                           ${TASK1_DIR} ${API_DIR})
    add_executable(test_task3_bfs ${TASK1_DIR}/task3_bfs.c ${TASK1_DIR}/maze.c
                                  tests/test_task3_bfs.c)
    target_include_directories(test_task3_bfs PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
                                              ${TASK1_DIR} ${API_DIR})
    add_executable(test_bfs_oracle ${TASK1_DIR}/task3_bfs.c ${TASK1_DIR}/maze.c
                                   tests/test_bfs_oracle.c)
    target_include_directories(test_bfs_oracle PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
                                                ${TASK1_DIR} ${API_DIR})
    target_compile_options(test_bfs_oracle PRIVATE -UNDEBUG)
    add_test(NAME bfs_oracle COMMAND test_bfs_oracle)
    add_executable(test_full_mission Mission.c MazeDfs.c ${TASK1_DIR}/task3_bfs.c
                                     ${TASK1_DIR}/maze.c ${TASK1_DIR}/mms.c
                                     tests/test_full_mission.c)
    target_include_directories(test_full_mission PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}
                                                 ${TASK1_DIR} ${API_DIR})
    foreach(test_target test_maze test_motion test_task1_demo
                        test_dfs_legacy test_maze_dfs test_task3_bfs test_full_mission)
        if(MSVC)
            target_compile_options(${test_target} PRIVATE /UNDEBUG)
        else()
            target_compile_options(${test_target} PRIVATE -UNDEBUG)
        endif()
    endforeach()
    add_test(NAME member1_input COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_package_input.py
        $<TARGET_FILE:micromouse>)
    add_test(NAME member1_display COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_member1_display.py
        $<TARGET_FILE:micromouse>)
    add_test(NAME maze COMMAND test_maze)
    add_test(NAME dfs_legacy COMMAND test_dfs_legacy)
    add_test(NAME maze_dfs COMMAND test_maze_dfs)
    add_test(NAME task3_bfs COMMAND test_task3_bfs)
    add_test(NAME full_mission COMMAND test_full_mission)
    set_tests_properties(full_mission PROPERTIES TIMEOUT 10)
    add_test(NAME protocol_task1 COMMAND ${Python3_EXECUTABLE}
        ${TASK1_DIR}/tests/test_protocol.py
        $<TARGET_FILE:test_task1_demo> $<TARGET_FILE:test_motion>)
    add_test(NAME protocol_integration COMMAND ${Python3_EXECUTABLE}
        ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_integrated_protocol.py
        $<TARGET_FILE:micromouse>)
endif()
