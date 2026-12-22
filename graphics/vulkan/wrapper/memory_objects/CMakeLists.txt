add_library(GraphicsVulkanWrapperMemoryObjects
	buffer.h buffer.cpp
	image.h image.cpp
	memory_objects_lib.h memory_objects_lib.cpp)
target_link_libraries(GraphicsVulkanWrapperMemoryObjects PUBLIC Vulkan::Vulkan)
target_link_libraries(GraphicsVulkanWrapperMemoryObjects PUBLIC GraphicsVulkanWrapperLogicalDevice GraphicsVulkanWrapperCommandBuffer)
