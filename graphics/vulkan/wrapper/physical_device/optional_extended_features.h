#pragma once

#include "graphics/vulkan/wrapper/physical_device/modifiers.h"

namespace graphics::vulkan {

struct PhysicalDeviceOptionalExtendedFeatures {
  AttachmentBasedFragmentShadingRateModifier fragmentShadingRateModifier;
};

}  // namespace graphics::vulkan
