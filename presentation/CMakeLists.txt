add_library(Presentation presentation.h layer_composer_xr.h graphics_plugin.h native_swapchain_presentation.h native_swapchain_presentation.cpp)

target_link_libraries(Presentation PRIVATE CommonAbstractions Platform)
