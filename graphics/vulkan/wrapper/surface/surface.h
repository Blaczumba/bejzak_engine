#pragma once

#include <vulkan/vulkan.h>

#include "graphics/vulkan/wrapper/instance/instance.h"
#include "platform/window/window.h"

namespace graphics::vulkan {

class Surface {
  Surface(VkSurfaceKHR surface, const Instance& instance) noexcept;

public:
  Surface() = default;

  static Surface create(const Instance& instance, const platform::Window& window);

  Surface(Surface&& other) noexcept;

  Surface& operator=(Surface&& other) noexcept;

  ~Surface();

  VkSurfaceKHR getVkSurface() const noexcept;

private:
  VkSurfaceKHR _surface = VK_NULL_HANDLE;
  const Instance* _instance = nullptr;
};

}  // namespace graphics::vulkan
