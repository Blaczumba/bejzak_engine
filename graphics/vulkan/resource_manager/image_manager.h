#pragma once

#include "common/ref/allocation_strategy.h"
#include "graphics/vulkan/resource_manager/ref.h"
#include "graphics/vulkan/wrapper/memory_objects/image.h"

namespace graphics::vulkan {

class ImageManager final {
public:
  ImageManager() = default;

  ~ImageManager() = default;

  Ref<Image> storeImage(Image&& image, const ImageMetadata& metadata);

private:
  common::AllocationStrategy<Image, common::AllocationPolicy::POOL_BASED> _allocationStrategy;
};

}  // namespace graphics::vulkan
