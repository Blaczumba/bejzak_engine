#pragma once

#include <tuple>
#include <variant>
#include <vulkan/vulkan.h>

#include "common/ref/ref_traits.h"
#include "graphics/vulkan/resource_manager/hasher.h"
#include "graphics/vulkan/wrapper/framebuffer/framebuffer.h"
#include "graphics/vulkan/wrapper/memory_allocator/allocation.h"
#include "graphics/vulkan/wrapper/memory_objects/buffer.h"
#include "graphics/vulkan/wrapper/memory_objects/image.h"
#include "graphics/vulkan/wrapper/sampler/sampler.h"

namespace graphics::vulkan {

// Binds the Vulkan wrappers to the common reference counting. The wrappers themselves know
// nothing about common: everything goes through common::ResourceTraits, specialized here.

template <typename T>
using VulkanObjectFor = typename common::ResourceTraits<T>::VulkanObject;

// Adds the Vulkan accessors to Ref<Resource> and WeakRef<Resource>. Empty, so it costs nothing.
template <typename Resource, typename Self>
class VulkanRefAccessors {
public:
  VulkanObjectFor<Resource> getVkResource() const {
    return (*static_cast<const Self&>(*this)).getVkResource();
  }

  std::tuple<VulkanObjectFor<Resource>, const common::MetadataFor<Resource>&>
  getVkResourceWithMetadata() const {
    const auto [resource, metadata] = static_cast<const Self&>(*this).getResourceWithMetadata();
    return {resource.getVkResource(), metadata};
  }
};

template <typename Resource, common::RefType type, typename VulkanObjectType, typename MetadataType>
struct VulkanResourceTraits {
  static constexpr common::RefType erasedType = type;
  using Metadata = MetadataType;
  using VulkanObject = VulkanObjectType;

  template <typename Self>
  using RefExtension = VulkanRefAccessors<Resource, Self>;
};

}  // namespace graphics::vulkan

template <>
struct common::ResourceTraits<graphics::vulkan::Sampler>
  : graphics::vulkan::VulkanResourceTraits<graphics::vulkan::Sampler, common::RefType::Sampler,
                                           VkSampler, graphics::vulkan::SamplerMetadata> {
  using Hasher = graphics::vulkan::SamplerHasher;
};

template <>
struct common::ResourceTraits<graphics::vulkan::Buffer>
  : graphics::vulkan::VulkanResourceTraits<graphics::vulkan::Buffer, common::RefType::Buffer,
                                           VkBuffer, graphics::vulkan::BufferMetadata> {};

template <>
struct common::ResourceTraits<graphics::vulkan::Image>
  : graphics::vulkan::VulkanResourceTraits<graphics::vulkan::Image, common::RefType::Image, VkImage,
                                           graphics::vulkan::ImageMetadata> {};

template <>
struct common::ResourceTraits<graphics::vulkan::VirtualAllocation>
  : graphics::vulkan::VulkanResourceTraits<
        graphics::vulkan::VirtualAllocation, common::RefType::VirtualAllocation,
        std::variant<VmaVirtualAllocation>, graphics::vulkan::VirtualAllocationMetadata> {};

template <>
struct common::ResourceTraits<graphics::vulkan::Framebuffer>
  : graphics::vulkan::
        VulkanResourceTraits<graphics::vulkan::Framebuffer, common::RefType::Framebuffer,
                             VkFramebuffer, graphics::vulkan::FramebufferMetadata> {};
