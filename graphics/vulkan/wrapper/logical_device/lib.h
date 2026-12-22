#pragma once

#include <vector>
#include <vulkan/vulkan.h>

#include "graphics/vulkan/wrapper/physical_device/physical_device.h"

namespace graphics::vulkan {

std::vector<VkDeviceQueueCreateInfo> getDeviceQueueCreateInfos(const QueueFamilyIndices& indices);

}  // namespace graphics::vulkan
