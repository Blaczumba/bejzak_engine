add_library(XrOpenxrCore core.h core.cpp)

target_link_libraries(XrOpenxrCore PRIVATE OpenXR::headers)
target_link_libraries(XrOpenxrCore PRIVATE XrOpenxrGraphicsContext)
