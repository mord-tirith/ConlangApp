add_executable(conlang_gui main.cpp mainwindow.cpp mainwindow.h)
target_link_libraries(conlang_gui PRIVATE conlang_core Qt6::Widgets Qt6::Core)
set_target_properties(conlang_gui PROPERTIES WIN32_EXECUTABLE FALSE)
