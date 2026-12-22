add_library(GraphicsVulkanWrapperSampler sampler.h sampler.cpp)

target_link_libraries(GraphicsVulkanWrapperSampler PUBLIC Vulkan::Vulkan)
target_link_libraries(GraphicsVulkanWrapperSampler PUBLIC GraphicsVulkanWrapperLogicalDevice)
