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
add_library(ConlangDatabase STATIC
	src/SQL/DatabaseManager.cpp
)

target_include_directories(ConlangDatabase
	PUBLIC
		inc
	PRIVATE
		"${CMAKE_CURRENT_BINARY_DIR}/generated"
)

target_link_libraries(ConlangDatabase
	PRIVATE SQLite3::SQLite3
)

# Test Interfaces
## Database Tests
add_executable(DatabaseTest
	tests/DatabaseTest.cpp
)

target_link_libraries(DatabaseTest
	PRIVATE ConlangDatabase
)
