add_library(XrOpenxrWrapperAction action_set.h action_set.cpp action.h action.cpp)

target_link_libraries(XrOpenxrWrapperAction PRIVATE OpenXR::headers)
