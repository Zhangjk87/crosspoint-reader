add_executable(CustomOtaTest CustomOtaTest.cpp ../../src/custom/custom_ota.cpp)

target_include_directories(CustomOtaTest PRIVATE ../../src)

target_link_libraries(CustomOtaTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(CustomOtaTest)
