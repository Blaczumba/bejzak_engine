add_library(CommonAbstractions asset_manager.h asset_manager.cpp contexts.h graphics_context.h)

target_link_libraries(CommonAbstractions PUBLIC glm::glm CommonModelLoaderImageLoader)
