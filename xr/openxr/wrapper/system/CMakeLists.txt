add_library(XrOpenxrWrapperSystem system.h system.cpp)

target_link_libraries(XrOpenxrWrapperSystem PRIVATE OpenXR::headers)
target_link_libraries(XrOpenxrWrapperSystem PUBLIC XrOpenxrWrapperInstance)
