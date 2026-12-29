add_library(GraphicsVulkanResourceManager asset_manager.h asset_manager.cpp pipeline_manager.h pipeline_manager.cpp 
hasher.h 
bindless_descriptor_set_writer.h bindless_descriptor_set_writer.cpp util.h sampler_manager.h sampler_manager.cpp
framebuffer_manager.h framebuffer_manager.cpp handle.h
ref.h buffer_manager.h buffer_manager.cpp image_manager.h image_manager.cpp)

target_link_libraries(GraphicsVulkanResourceManager PUBLIC Vulkan::Vulkan glm::glm)
target_link_libraries(GraphicsVulkanResourceManager PUBLIC Graphics CommonModelLoader CommonRef GraphicsVulkanWrapperLogicalDevice GraphicsVulkanWrapperMemoryObjects GraphicsVulkanWrapperSampler CommonUtil GraphicsVulkanWrapperUtil)

# TODO: refactor
if (ANDROID)
    target_compile_definitions(GraphicsVulkanResourceManager PRIVATE SHADERS_PATH="shaders/")
else ()
    target_compile_definitions(GraphicsVulkanResourceManager PRIVATE SHADERS_PATH="${PROJECT_SOURCE_DIR}/shaders/")
endif ()