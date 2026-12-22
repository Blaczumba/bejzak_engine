add_library(XrOpenxrWrapperGraphicsPlugin graphics_plugin.h graphics_plugin_factory.h graphics_plugin_factory.cpp)

if (Vulkan_FOUND)
    target_compile_definitions(XrOpenxrWrapperGraphicsPlugin PUBLIC XR_USE_GRAPHICS_API_VULKAN)

    add_library(XrOpenxrWrapperGraphicsPluginVulkan graphics_plugin_vulkan.h graphics_plugin_vulkan.cpp)
    target_link_libraries(XrOpenxrWrapperGraphicsPluginVulkan PUBLIC Vulkan::Vulkan OpenXR::headers spdlog)
    target_link_libraries(XrOpenxrWrapperGraphicsPluginVulkan PUBLIC GraphicsVulkanGraphicsContext)

    target_compile_definitions(XrOpenxrWrapperGraphicsPluginVulkan PUBLIC XR_USE_GRAPHICS_API_VULKAN)

    target_link_libraries(XrOpenxrWrapperGraphicsPlugin PRIVATE XrOpenxrWrapperGraphicsPluginVulkan)
endif ()

target_link_libraries(XrOpenxrWrapperGraphicsPlugin PUBLIC CommonAbstractions PresentationGraphicsCommunication)
