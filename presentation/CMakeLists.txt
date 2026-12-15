add_library(Presentation presentation.h layer_composer_xr.h graphics_plugin.h native_swapchain_presentation.h native_swapchain_presentation.cpp)

target_link_libraries(Presentation PRIVATE CommonAbstractions Platform)

target_include_directories(Presentation PRIVATE ${PROJECT_SOURCE_DIR})
target_include_directories(Presentation PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})