# Minimal settings
cmake_minimum_required(VERSION 3.20)

project(ConlangApp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Dependencies
find_package(SQLite3 REQUIRED)

# Database
## Schema generation
set_property(DIRECTORY APPEND PROPERTY
	CMAKE_CONFIGURE_DEPENDS
	"${CMAKE_CURRENT_SOURCE_DIR}/resources/schema.sql"
)

file(READ
	"${CMAKE_CURRENT_SOURCE_DIR}/resources/schema.sql"
	DATABASE_SCHEMA
)

configure_file(
	"${CMAKE_CURRENT_SOURCE_DIR}/resources/Schema.hpp.in"
	"${CMAKE_CURRENT_BINARY_DIR}/generated/Schema.hpp"
	@ONLY
)

## Library
add_library(ConlangSavefile STATIC
	src/savefile/SavefileManager.cpp
	src/savefile/SQLiteConnection.cpp
)

target_include_directories(ConlangSavefile
	PUBLIC
		inc
	PRIVATE
		"${CMAKE_CURRENT_BINARY_DIR}/generated"
)

target_link_libraries(ConlangSavefile
	PRIVATE SQLite3::SQLite3
)

# Savefile tests

enable_testing()

add_executable(SavefileTest
    tests/SavefileTest.cpp
)

target_link_libraries(SavefileTest
    PRIVATE ConlangSavefile
)

add_test(
    NAME SavefileLifecycle
    COMMAND SavefileTest
)