add_library(XrOpenxrGraphicsContext graphics_context.h graphics_context_factory.h graphics_context_factory.cpp)

if (Vulkan_FOUND)
    target_compile_definitions(XrOpenxrGraphicsContext PUBLIC XR_USE_GRAPHICS_API_VULKAN)

    add_library(XrOpenxrGraphicsContextVulkan graphics_context_vulkan.h graphics_context_vulkan.cpp)
    target_link_libraries(XrOpenxrGraphicsContextVulkan PUBLIC Vulkan::Vulkan OpenXR::headers spdlog)
    target_link_libraries(XrOpenxrGraphicsContextVulkan PUBLIC GraphicsVulkanGraphicsContext)

    target_compile_definitions(XrOpenxrGraphicsContextVulkan PUBLIC XR_USE_GRAPHICS_API_VULKAN)

    target_link_libraries(XrOpenxrGraphicsContext PRIVATE XrOpenxrGraphicsContextVulkan)
endif ()

target_link_libraries(XrOpenxrGraphicsContext PUBLIC Graphics PresentationGraphicsCommunication)
