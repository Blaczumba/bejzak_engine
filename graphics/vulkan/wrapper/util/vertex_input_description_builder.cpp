#include "vertex_input_description_builder.h"

#include <span>
#include <tuple>
#include <vulkan/vulkan.h>

namespace graphics::vulkan {

VertexInputDescriptionBuilder& VertexInputDescriptionBuilder::finishBinding(
    VkVertexInputRate vertexInputRate) {
  _VkVertexInputBindingDescription.emplace_back(_currentBinding, _currentOffset, vertexInputRate);
  _currentBinding = _currentOffset = 0;
  return *this;
}

std::tuple<std::span<const VkVertexInputBindingDescription>,
           std::span<const VkVertexInputAttributeDescription>>
VertexInputDescriptionBuilder::getDescription() const noexcept {
  return std::make_tuple(
      std::span(_VkVertexInputBindingDescription), std::span(_vkVertexInputAttributeDescription));
}

}  // namespace graphics::vulkan
