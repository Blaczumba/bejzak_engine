add_library(GraphicsVulkanWrapperDescriptorSet 
	descriptor_set.h descriptor_set.cpp
	descriptor_pool.h descriptor_pool.cpp
	descriptor_set_layout.h descriptor_set_layout.cpp
	descriptor_set_writer.h descriptor_set_writer.cpp
	descriptor_set_writer_lib.h
    lib.h lib.cpp)

target_link_libraries(GraphicsVulkanWrapperDescriptorSet PRIVATE Vulkan::Vulkan)
target_link_libraries(GraphicsVulkanWrapperDescriptorSet PUBLIC GraphicsVulkanWrapperLogicalDevice GraphicsVulkanWrapperMemoryObjects)
