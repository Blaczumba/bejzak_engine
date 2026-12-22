set(TEST_NAME BejzakEngineTests)

add_executable(${TEST_NAME} test_vulkan.cpp)
target_link_libraries(${TEST_NAME} PRIVATE GTest::gtest GTest::gtest_main glm::glm)
