cmake_minimum_required(VERSION 3.0)
project(demo)
set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)
include_directories(${PROJECT_SOURCE_DIR}/include)

add_executable(main main.cpp)
target_link_libraries(main -lpthread)