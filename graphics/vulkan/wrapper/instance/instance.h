#pragma once

#include <span>
#include <string_view>
#include <vulkan/vulkan.h>

#include "lib/buffer/buffer.h"

namespace graphics::vulkan {

class Instance {
  Instance(VkInstance instance) noexcept;

public:
  // Other objects keep a reference to the instance, so its address must not change.
  Instance(const Instance&) = delete;

  Instance& operator=(const Instance&) = delete;

  ~Instance();

  static Instance create(
      std::string_view engineName, std::span<const char* const> requiredExtensions,
      PFN_vkDebugUtilsMessengerCallbackEXT debugCallback);

  static Instance wrap(VkInstance instance);

  VkInstance getVkInstance() const noexcept;

  lib::Buffer<VkPhysicalDevice> getAvailablePhysicalDevices() const;

private:
  const VkInstance _instance;
};

}  // namespace graphics::vulkan
