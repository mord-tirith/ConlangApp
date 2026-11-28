add_executable(conlang_tests test_roundtrip.cpp)
target_link_libraries(conlang_tests PRIVATE conlang_core GTest::gtest GTest::gtest_main)
add_test(NAME conlang_tests COMMAND conlang_tests)
