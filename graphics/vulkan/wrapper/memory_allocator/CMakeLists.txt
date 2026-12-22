add_library(GraphicsVulkanWrapperMemoryAllocator memory_allocator.h memory_allocator.cpp allocation.h allocation.cpp)

target_link_libraries(GraphicsVulkanWrapperMemoryAllocator PUBLIC vma Vulkan::Vulkan)

# TODO: for VR headset it is necessary (refactor it to accept any SDK version)
target_compile_definitions(GraphicsVulkanWrapperMemoryAllocator PRIVATE VMA_VULKAN_VERSION=1002000)
