#pragma once

#include <vulkan/vulkan.h>

namespace graphics::vulkan {

constexpr VkDescriptorType getDescriptorType(VkBufferUsageFlags usageFlags) {
  if ((usageFlags & VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT) == VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT) {
    return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
  }
  if ((usageFlags & VK_BUFFER_USAGE_STORAGE_BUFFER_BIT) == VK_BUFFER_USAGE_STORAGE_BUFFER_BIT) {
    return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
  }
  return VK_DESCRIPTOR_TYPE_MAX_ENUM;
}

constexpr VkDescriptorType getDescriptorTypeDynamic(VkBufferUsageFlags usageFlags) {
  if ((usageFlags & VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT) == VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT) {
    return VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC;
  }
  if ((usageFlags & VK_BUFFER_USAGE_STORAGE_BUFFER_BIT) == VK_BUFFER_USAGE_STORAGE_BUFFER_BIT) {
    return VK_DESCRIPTOR_TYPE_STORAGE_BUFFER_DYNAMIC;
  }
  return VK_DESCRIPTOR_TYPE_MAX_ENUM;
}

}  // namespace graphics::vulkan
