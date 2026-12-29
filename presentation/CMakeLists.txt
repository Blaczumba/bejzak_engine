add_library(Presentation presentation.h presentation_plugin.h present_resources.h layer_composer_xr.h graphics_context.h native_swapchain_presentation.h native_swapchain_presentation.cpp)

target_link_libraries(Presentation PRIVATE Graphics Platform)
