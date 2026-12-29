add_library(XrOpenxrInputManager input_manager.h input_manager.cpp)

target_link_libraries(XrOpenxrInputManager PRIVATE OpenXR::headers spdlog glm::glm)
target_link_libraries(XrOpenxrInputManager PRIVATE XrOpenxrWrapperAction)
