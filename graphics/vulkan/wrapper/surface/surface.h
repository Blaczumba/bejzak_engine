#pragma once

#include <vulkan/vulkan.h>

#include "graphics/vulkan/wrapper/instance/instance.h"
#include "platform/window/window.h"

namespace graphics::vulkan {

class Surface {
  Surface(VkSurfaceKHR surface, const Instance& instance) noexcept;

public:
  Surface(const Surface&) = delete;

  Surface& operator=(const Surface&) = delete;

  static Surface create(const Instance& instance, const platform::Window& window);

  ~Surface();

  VkSurfaceKHR getVkSurface() const noexcept;

private:
  const VkSurfaceKHR _surface;

  const Instance& _instance;
};

}  // namespace graphics::vulkan
