add_library(GraphicsVulkanWrapperRenderPass
	render_pass.h render_pass.cpp
	attachment_layout.h attachment_layout.cpp
)
target_link_libraries(GraphicsVulkanWrapperRenderPass PUBLIC GraphicsVulkanWrapperLogicalDevice GraphicsVulkanWrapperUtil)
target_link_libraries(GraphicsVulkanWrapperRenderPass PUBLIC Vulkan::Vulkan)
