cmake_minimum_required(VERSION 3.10)
project(UanCongestionControl)

# 设置C++标准
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 查找NS-3
find_package(ns3 REQUIRED)

# 添加可执行文件
add_executable(uan-congestion-control
    uan-congestion-control.cc
)

# 链接NS-3库
target_link_libraries(uan-congestion-control
    ${ns3_LIBRARIES}
)

# 设置包含目录
target_include_directories(uan-congestion-control PRIVATE
    ${ns3_INCLUDE_DIRS}
)
