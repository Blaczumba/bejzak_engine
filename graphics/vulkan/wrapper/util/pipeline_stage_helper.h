#pragma once

#include <vulkan/vulkan.h>

namespace graphics::vulkan {

struct PipelineStageInfo {
  VkAccessFlags accessFlags;
  VkPipelineStageFlags stageFlags;
};

PipelineStageInfo sourceStageAndAccessMask(VkImageLayout layout);

PipelineStageInfo destinationStageAndAccessMask(VkImageLayout layout);

}  // namespace graphics::vulkan
