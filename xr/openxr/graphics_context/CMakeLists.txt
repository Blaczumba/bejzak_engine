# API independent interfaces.
add_library(XrOpenxrGraphicsContext INTERFACE)
target_link_libraries(XrOpenxrGraphicsContext INTERFACE OpenXR::headers Graphics PresentationGraphicsCommunication)

if (Vulkan_FOUND)
    add_library(XrOpenxrGraphicsContextVulkan
        graphics_api_vulkan.h graphics_api_vulkan.cpp
        graphics_context_vulkan.h graphics_context_vulkan.cpp)
    target_link_libraries(XrOpenxrGraphicsContextVulkan PUBLIC XrOpenxrGraphicsContext)
    target_link_libraries(XrOpenxrGraphicsContextVulkan PUBLIC Vulkan::Vulkan OpenXR::headers spdlog)
    target_link_libraries(XrOpenxrGraphicsContextVulkan PUBLIC GraphicsVulkanGraphicsContext)

    target_compile_definitions(XrOpenxrGraphicsContextVulkan PUBLIC XR_USE_GRAPHICS_API_VULKAN)
endif ()
