add_library(XrOpenxrWrapperInputManager input_manager.h input_manager.cpp)

target_link_libraries(XrOpenxrWrapperInputManager PRIVATE OpenXR::headers spdlog glm::glm)
target_link_libraries(XrOpenxrWrapperInputManager PRIVATE XrOpenxrWrapperAction)
