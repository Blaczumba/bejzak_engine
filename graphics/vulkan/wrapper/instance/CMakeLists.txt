add_library(GraphicsVulkanWrapperInstance instance.h instance.cpp validation_layers.h)

target_link_libraries(GraphicsVulkanWrapperInstance PUBLIC Vulkan::Vulkan)
