add_library(XrOpenxrWrapperSession session.h session.cpp)

target_link_libraries(XrOpenxrWrapperSession PRIVATE OpenXR::headers)
