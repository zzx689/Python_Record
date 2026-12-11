cmake_minimum_required(VERSION 3.16)
project(opencv_demo LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenCV REQUIRED)
message(STATUS "Found OpenCV ${OpenCV_VERSION}")

# 根目录下每个 .cpp 编译成一个独立可执行文件
file(GLOB APP_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/*.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp)
foreach(src ${APP_SOURCES})
    get_filename_component(app_name ${src} NAME_WE)
    add_executable(${app_name} ${src})
    target_include_directories(${app_name} PRIVATE ${OpenCV_INCLUDE_DIRS})
    target_link_libraries(${app_name} PRIVATE ${OpenCV_LIBS})
    message(STATUS "  executable: ${app_name}")
endforeach()