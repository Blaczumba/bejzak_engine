#pragma once

#include <vulkan/vulkan.h>

#include "graphics/format.h"

namespace graphics::vulkan {

constexpr VkFormat translateFormat(Format format) {
  switch (format) {
    case Format::B8G8R8A8_SRGB:
      return VK_FORMAT_B8G8R8A8_SRGB;
    case Format::R8G8B8A8_SRGB:
      return VK_FORMAT_R8G8B8A8_SRGB;
    case Format::B8G8R8A8_UNORM:
      return VK_FORMAT_B8G8R8A8_UNORM;
    case Format::R8G8B8A8_UNORM:
      return VK_FORMAT_R8G8B8A8_UNORM;
  }
  return VK_FORMAT_UNDEFINED;
}

}  // namespace graphics::vulkan
