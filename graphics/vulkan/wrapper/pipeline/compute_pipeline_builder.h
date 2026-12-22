#pragma once

#include <optional>
#include <vulkan/vulkan.h>

#include "graphics/vulkan/wrapper/pipeline/pipeline.h"
#include "graphics/vulkan/wrapper/pipeline/pipeline_layout.h"

namespace graphics::vulkan {

class ComputePipelineBuilder {
public:
  Pipeline createPipeline(const PipelineLayout& pipelineLayout);

  ComputePipelineBuilder& withShaderStageCreateInfo(
      const VkPipelineShaderStageCreateInfo& shaderStage);

private:
  std::optional<VkPipelineShaderStageCreateInfo> _shaderStage;
};

}  // namespace graphics::vulkan
