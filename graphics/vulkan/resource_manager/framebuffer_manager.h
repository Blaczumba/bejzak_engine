#pragma once

#include <span>
#include <unordered_map>
#include <vulkan/vulkan.h>

#include "common/ref/allocation_strategy.h"
#include "graphics/vulkan/resource_manager/ref.h"
#include "graphics/vulkan/wrapper/framebuffer/framebuffer.h"
#include "graphics/vulkan/wrapper/memory_objects/image.h"
#include "lib/buffer/buffer.h"

namespace graphics::vulkan {

class FramebufferManager {
public:
  FramebufferManager() noexcept = default;

  ~FramebufferManager() = default;

  Ref<Framebuffer> storeFramebuffer(
      Framebuffer&& framebuffer, const FramebufferMetadata& metadata,
      std::span<const Ref<Image>> attachments, VkImageView swapchainView = VK_NULL_HANDLE);

private:
  struct FramebufferDependencies {
    lib::Buffer<Ref<Image>> imageRefs;
    VkImageView swapchainImageView;
  };

  common::AllocationStrategy<Framebuffer, common::AllocationPolicy::POOL_BASED> _allocationStrategy;
  std::unordered_map<VkFramebuffer, FramebufferDependencies> _dependencies;
};

}  // namespace graphics::vulkan
