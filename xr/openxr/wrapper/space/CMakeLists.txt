add_library(XrOpenxrWrapperSpace space.h space.cpp)

target_link_libraries(XrOpenxrWrapperSpace PRIVATE OpenXR::headers)
