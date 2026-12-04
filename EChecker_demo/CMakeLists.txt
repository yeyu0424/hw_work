cmake_minimum_required(VERSION 3.5)

project(example)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

aux_source_directory(src DIR_SRCS)

add_library(example SHARED ${DIR_SRCS})
