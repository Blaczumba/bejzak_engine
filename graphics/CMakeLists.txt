add_library(Graphics asset_manager.h asset_manager.cpp graphics_context.h format.h)

target_link_libraries(Graphics PUBLIC CommonAbstractions CommonModelLoaderImageLoader)

if(Vulkan_FOUND)
	add_subdirectory(vulkan)
endif()
