add_executable(CustomTest
  CustomTest.cpp
  ../../lib/Epub/Epub/CjkBreaks.cpp
  ../../lib/Epub/Epub/hyphenation/HyphenationCommon.cpp
  ../../lib/Utf8/Utf8.cpp
  ../../src/custom/custom_config.cpp
  ../../src/custom/custom_ota.cpp
  ../../src/custom/custom_volume.cpp
)

target_include_directories(CustomTest PRIVATE
  ../../src
  ../../lib/CustomCjk
  ../../lib/CustomTls
  ../../lib/Epub
  ../../lib/Utf8
)

target_link_libraries(CustomTest PRIVATE
  crosspoint_test_common
  GTest::gtest_main
)

gtest_discover_tests(CustomTest)
