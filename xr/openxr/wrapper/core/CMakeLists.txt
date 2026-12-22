add_library(XrOpenxrWrapperCore core.h core.cpp)

target_link_libraries(XrOpenxrWrapperCore PRIVATE OpenXR::headers)
target_link_libraries(XrOpenxrWrapperCore PRIVATE XrOpenxrWrapperGraphicsPlugin)
