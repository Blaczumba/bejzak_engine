#pragma once

#include <vulkan/vulkan.h>

#include "graphics/format.h"

namespace vlkn {

constexpr VkFormat translateFormat(graphics::Format format) {
  switch (format) {
    case graphics::Format::B8G8R8A8_SRGB:
      return VK_FORMAT_B8G8R8A8_SRGB;
    case graphics::Format::R8G8B8A8_SRGB:
      return VK_FORMAT_R8G8B8A8_SRGB;
    case graphics::Format::B8G8R8A8_UNORM:
      return VK_FORMAT_B8G8R8A8_UNORM;
    case graphics::Format::R8G8B8A8_UNORM:
      return VK_FORMAT_R8G8B8A8_UNORM;
  }
  return VK_FORMAT_UNDEFINED;
}

}  // namespace vlkn
