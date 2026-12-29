#include "debug_messenger.h"

#include <vulkan/vulkan.h>

#include "common/util/engine_exception.h"
#include "debug_messenger_utils.h"
#include "graphics/vulkan/wrapper/instance/instance.h"
#include "graphics/vulkan/wrapper/util/check.h"

namespace graphics::vulkan {

DebugMessenger::DebugMessenger(
    const Instance& instance, VkDebugUtilsMessengerEXT debugUtilsMessenger) noexcept
  : _instance(&instance), _debugUtilsMessenger(debugUtilsMessenger) {}

DebugMessenger DebugMessenger::create(
    const Instance& instance, PFN_vkDebugUtilsMessengerCallbackEXT debugCallback) {
  const VkDebugUtilsMessengerCreateInfoEXT createInfo =
      populateDebugMessengerCreateInfoUtility(debugCallback);
  VkDebugUtilsMessengerEXT debugUtilsMessenger;
  if (auto func = (PFN_vkCreateDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
          instance.getVkInstance(), "vkCreateDebugUtilsMessengerEXT");
      func != nullptr) {
    CHECK_VKCMD(func(instance.getVkInstance(), &createInfo, nullptr, &debugUtilsMessenger),
                "Failed to create VkDebugUtilsMessengerEXT.");
  } else {
    throw EngineException("vkCreateDebugUtilsMessengerEXT was not found.");
  }
  return DebugMessenger(instance, debugUtilsMessenger);
}

DebugMessenger::~DebugMessenger() {
  if (_debugUtilsMessenger == VK_NULL_HANDLE) {
    return;
  }
  auto func = (PFN_vkDestroyDebugUtilsMessengerEXT)vkGetInstanceProcAddr(
      _instance->getVkInstance(), "vkDestroyDebugUtilsMessengerEXT");
  if (func != nullptr) {
    func(_instance->getVkInstance(), _debugUtilsMessenger, nullptr);
  }
}

}  // namespace graphics::vulkan
