cmake_minimum_required(VERSION 3.14)
project(threadpool LANGUAGES CXX)

# 线程池为纯头文件模板实现，编译一个 TU 生成动态库
add_library(threadpool SHARED src/threadpool.cpp)

target_include_directories(threadpool
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(threadpool PUBLIC cxx_std_17)

find_package(Threads REQUIRED)
target_link_libraries(threadpool PUBLIC Threads::Threads)
