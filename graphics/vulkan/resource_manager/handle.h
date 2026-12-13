#pragma once

#include <tuple>
#include <variant>

#include "common/ref/ref_traits.h"
#include "graphics/vulkan/resource_manager/hasher.h"
#include "graphics/vulkan/wrapper/framebuffer/framebuffer.h"
#include "graphics/vulkan/wrapper/memory_allocator/allocation.h"
#include "graphics/vulkan/wrapper/memory_objects/buffer.h"
#include "graphics/vulkan/wrapper/memory_objects/image.h"
#include "graphics/vulkan/wrapper/sampler/sampler.h"

// Binds the Vulkan wrappers to the common reference counting. The wrappers themselves know
// nothing about common: everything goes through common::ResourceTraits, specialized here.

template <typename T>
using VulkanObjectFor = typename common::ResourceTraits<T>::VulkanObject;

// Adds the Vulkan accessors to Ref<Resource> and WeakRef<Resource>. Empty, so it costs nothing.
template <typename Resource, typename Self>
class VulkanRefAccessors {
public:
  VulkanObjectFor<Resource> getVkResource() const {
    return (*self()).getVkResource();
  }

  std::tuple<VulkanObjectFor<Resource>, const common::MetadataFor<Resource>&>
  getVkResourceWithMetadata() const {
    const auto [resource, metadata] = self().getResourceWithMetadata();
    return {resource.getVkResource(), metadata};
  }

private:
  const Self& self() const noexcept {
    return static_cast<const Self&>(*this);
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

template <>
struct common::ResourceTraits<Sampler>
  : VulkanResourceTraits<Sampler, common::RefType::Sampler, VkSampler, SamplerMetadata> {
  using Hasher = SamplerHasher;
};

template <>
struct common::ResourceTraits<Buffer>
  : VulkanResourceTraits<Buffer, common::RefType::Buffer, VkBuffer, BufferMetadata> {};

template <>
struct common::ResourceTraits<Image>
  : VulkanResourceTraits<Image, common::RefType::Image, VkImage, ImageMetadata> {};

template <>
struct common::ResourceTraits<VirtualAllocation>
  : VulkanResourceTraits<VirtualAllocation, common::RefType::VirtualAllocation,
                         std::variant<VmaVirtualAllocation>, VirtualAllocationMetadata> {};

template <>
struct common::ResourceTraits<Framebuffer>
  : VulkanResourceTraits<Framebuffer, common::RefType::Framebuffer, VkFramebuffer,
                         FramebufferMetadata> {};

// The Vulkan layer keeps using the unqualified names it used before.
using common::ErasedTypeOf;
using common::HandleFor;
using common::HasherFor;
using common::MAX_NUMBER_OF;
using common::MetadataFor;
using common::NAME_OF;
