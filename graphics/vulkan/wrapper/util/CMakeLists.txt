add_library(GraphicsVulkanWrapperUtil vertex_input_description_builder.h vertex_input_description_builder.cpp
util.h util.cpp
pipeline_stage_helper.h pipeline_stage_helper.cpp)

target_link_libraries(GraphicsVulkanWrapperUtil PUBLIC Vulkan::Vulkan glm::glm)
