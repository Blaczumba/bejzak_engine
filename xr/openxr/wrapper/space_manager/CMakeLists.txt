add_library(XrOpenxrWrapperSpaceManager space_manager.h space_manager.cpp)

target_link_libraries(XrOpenxrWrapperSpaceManager PRIVATE OpenXR::headers)
target_link_libraries(XrOpenxrWrapperSpaceManager PRIVATE XrOpenxrWrapperSpace)
