add_library(XrOpenxrSpaceManager space_manager.h space_manager.cpp)

target_link_libraries(XrOpenxrSpaceManager PRIVATE OpenXR::headers)
target_link_libraries(XrOpenxrSpaceManager PRIVATE XrOpenxrWrapperSpace)
