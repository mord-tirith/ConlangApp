add_library(conlang_core STATIC domain.h persistence.h persistence.cpp)
target_include_directories(conlang_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(conlang_core PUBLIC SQLite3::SQLite3)
