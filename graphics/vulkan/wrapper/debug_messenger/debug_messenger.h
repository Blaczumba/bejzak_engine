#pragma once

#include <vulkan/vulkan.h>

#include "graphics/vulkan/wrapper/instance/instance.h"

namespace graphics::vulkan {

class DebugMessenger {
  DebugMessenger(const Instance& instance, VkDebugUtilsMessengerEXT debugUtilsMessenger) noexcept;

public:
  // Creates an empty messenger, used when the validation layers are disabled.
  DebugMessenger() noexcept = default;

  DebugMessenger(const DebugMessenger&) = delete;

  DebugMessenger& operator=(const DebugMessenger&) = delete;

  static DebugMessenger create(
      const Instance& instance, PFN_vkDebugUtilsMessengerCallbackEXT debugCallback);

  ~DebugMessenger();

private:
  VkDebugUtilsMessengerEXT _debugUtilsMessenger = VK_NULL_HANDLE;

  const Instance* _instance = nullptr;
};

}  // namespace graphics::vulkan
