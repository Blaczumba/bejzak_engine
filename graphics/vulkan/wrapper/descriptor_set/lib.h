#pragma once

#include <span>
#include <vulkan/vulkan.h>

namespace graphics::vulkan {

class DescriptorPool;

namespace internal {

void allocateDescriptorSets(
    const DescriptorPool& descriptorPool, std::span<const VkDescriptorSetLayout> layouts,
    VkDescriptorSet* descriptorSets);

}  // namespace internal

}  // namespace graphics::vulkan
