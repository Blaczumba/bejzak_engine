#include "graphics/vulkan/resource_manager/framebuffer_manager.h"

#include <span>
#include <utility>
#include <vulkan/vulkan.h>

#include "graphics/vulkan/resource_manager/ref.h"
#include "graphics/vulkan/wrapper/framebuffer/framebuffer.h"
#include "graphics/vulkan/wrapper/memory_objects/image.h"
#include "lib/buffer/buffer.h"

namespace graphics::vulkan {

Ref<Framebuffer> FramebufferManager::storeFramebuffer(
    Framebuffer&& framebuffer, const FramebufferMetadata& metadata,
    std::span<const Ref<Image>> attachments, VkImageView swapchainView) {
  _dependencies.emplace(
      framebuffer.getVkFramebuffer(),
      FramebufferDependencies{
        .imageRefs = lib::Buffer<Ref<Image>>(std::cbegin(attachments), std::cend(attachments)),
        .swapchainImageView = swapchainView});
  return _allocationStrategy.transferResource(std::move(framebuffer), metadata);
}

}  // namespace graphics::vulkan
