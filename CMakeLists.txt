cmake_minimum_required(VERSION 3.10)
project(OSLab4 C)

set(CMAKE_C_STANDARD 11)

add_executable(sensor_simulator sensor_simulator.c)
add_executable(logger logger.c)