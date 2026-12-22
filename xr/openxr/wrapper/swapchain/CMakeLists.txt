add_library(XrOpenxrWrapperSwapchain swapchain.h swapchain.cpp)

target_link_libraries(XrOpenxrWrapperSwapchain PRIVATE OpenXR::headers)
target_link_libraries(XrOpenxrWrapperSwapchain PRIVATE XrOpenxrWrapperSession)
