add_library(OpenxrInputManager input_manager.h input_manager.cpp)

target_link_libraries(OpenxrInputManager PRIVATE OpenXR::headers spdlog glm::glm)
target_link_libraries(OpenxrInputManager PRIVATE OpenxrAction)

target_include_directories(OpenxrInputManager PRIVATE ${PROJECT_SOURCE_DIR})
target_include_directories(OpenxrInputManager PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
