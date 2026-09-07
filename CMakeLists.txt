cmake_minimum_required(VERSION 3.14)
project(threadpool LANGUAGES CXX)

# 模块嵌入顶层 chat 工程构建，动态库输出由顶层统一指向 chat/lib
# 线程池为纯头文件库：四个池是头文件内联类，SyncQueue* 是类模板。
# 仅 include 头文件不会产生任何导出符号，因此由 src/threadpool.cpp
# 进行显式模板实例化并引用各池公开接口，把实现代码发射到动态库中。
add_library(threadpool SHARED
    src/threadpool.cpp
)

target_include_directories(threadpool
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_compile_features(threadpool PUBLIC cxx_std_17)

find_package(Threads REQUIRED)
target_link_libraries(threadpool PUBLIC Threads::Threads)

add_library(lib::threadpool ALIAS threadpool)