add_library(GraphicsVulkanWrapperSurface surface.h surface.cpp)

target_link_libraries(GraphicsVulkanWrapperSurface PUBLIC Vulkan::Vulkan GraphicsVulkanWrapperInstance)
target_link_libraries(GraphicsVulkanWrapperSurface PUBLIC PlatformWindow)
