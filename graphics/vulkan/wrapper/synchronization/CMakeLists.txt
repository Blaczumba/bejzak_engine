add_library(GraphicsVulkanWrapperSynchronization fence.h fence.cpp semaphore.h semaphore.cpp)

target_link_libraries(GraphicsVulkanWrapperSynchronization PUBLIC Vulkan::Vulkan GraphicsVulkanWrapperLogicalDevice)
