#pragma once

#include <vulkan/vulkan.h>

namespace graphics::vulkan {

VkDebugUtilsMessengerCreateInfoEXT populateDebugMessengerCreateInfoUtility(
    PFN_vkDebugUtilsMessengerCallbackEXT debugCallback) noexcept;

}  // namespace graphics::vulkan
