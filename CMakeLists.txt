cmake_minimum_required(VERSION 3.25.1)
project(log)

set(CMAKE_CXX_STANDARD 17)

add_executable(log src/main.cpp src/config_manager.cpp src/can_interface.cpp)
target_include_directories(log PUBLIC ${CMAKE_SOURCE_DIR}/include)