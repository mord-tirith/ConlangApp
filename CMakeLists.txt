cmake_minimum_required(VERSION 3.16)
project(ConlangApp VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Core)
find_package(SQLite3 REQUIRED)
find_package(GTest REQUIRED)

add_subdirectory(src)
add_subdirectory(gui)
add_subdirectory(tests)
