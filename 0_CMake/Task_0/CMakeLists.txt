cmake_minimum_required(VERSION 4.3)
project(point_stats LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

#模块1：core基础点结构、几何计算
add_library(core_lib STATIC
    modules/core/src/point.cpp
    modules/core/src/vec_math.cpp
)

#模块2：stats统计分析与包围盒，依赖core
add_library(stats_lib STATIC
    modules/stats/src/summary.cpp
    modules/stats/src/bounding_box.cpp
)
target_link_libraries(stats_lib PRIVATE core_lib)

#模块3：io——文件读取、打印结果，依赖core
add_library(io_lib STATIC
    modules/io/src/loader.cpp
    modules/io/src/printer.cpp
)
target_link_libraries(io_lib PRIVATE core_lib)

#可执行程序1：完整点集统计分析
add_executable(analyzer apps/analyzer/main.cpp)
target_link_libraries(analyzer PRIVATE stats_lib io_lib)

#可执行程序2：数据校验，不依赖stats_lib
add_executable(validator apps/validator/main.cpp)
target_link_libraries(validator PRIVATE io_lib)
