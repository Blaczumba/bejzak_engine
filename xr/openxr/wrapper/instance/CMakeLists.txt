add_library(XrOpenxrWrapperInstance instance.h instance.cpp)

target_link_libraries(XrOpenxrWrapperInstance PRIVATE OpenXR::headers)
