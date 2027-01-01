add_executable(TapUnlockTest TapUnlockTest.cpp)

target_include_directories(TapUnlockTest PRIVATE ../../src)

target_link_libraries(TapUnlockTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(TapUnlockTest)
