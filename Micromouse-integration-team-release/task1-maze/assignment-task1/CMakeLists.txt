cmake_minimum_required(VERSION 3.16)
project(ERA213_Maze C)
include(CTest)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-Wall -Wextra -Wpedantic -Werror)
endif()

set(API_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../mms-c-master")
# 与整合版的 task1_map 保持一致，不把 BFS 算法放入地图库。
add_library(task1_map STATIC maze.c mms.c "${API_DIR}/API.c")
target_include_directories(task1_map PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" "${API_DIR}")

add_executable(task1_demo main.c demo.c)
target_link_libraries(task1_demo PRIVATE task1_map)
add_executable(task1_starter "${API_DIR}/Main.c" demo.c)
target_link_libraries(task1_starter PRIVATE task1_map)

if(BUILD_TESTING)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    add_executable(test_maze tests/test_maze.c)
    target_link_libraries(test_maze PRIVATE task1_map)
    add_executable(test_motion tests/motion_driver.c)
    target_link_libraries(test_motion PRIVATE task1_map)
    # Release 模式也要执行测试断言。
    foreach(TEST_TARGET test_maze test_motion)
        if(MSVC)
            target_compile_options(${TEST_TARGET} PRIVATE /UNDEBUG)
        else()
            target_compile_options(${TEST_TARGET} PRIVATE -UNDEBUG)
        endif()
    endforeach()
    add_test(NAME maze COMMAND test_maze)
    add_test(NAME protocol_demo COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_protocol.py"
        "$<TARGET_FILE:task1_demo>" "$<TARGET_FILE:test_motion>")
    add_test(NAME protocol_starter COMMAND "${Python3_EXECUTABLE}"
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_protocol.py"
        "$<TARGET_FILE:task1_starter>" "$<TARGET_FILE:test_motion>")
endif()
