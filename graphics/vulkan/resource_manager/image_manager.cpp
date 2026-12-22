#include "graphics/vulkan/resource_manager/image_manager.h"

#include <utility>

#include "graphics/vulkan/resource_manager/ref.h"
#include "graphics/vulkan/wrapper/memory_objects/image.h"

namespace graphics::vulkan {

Ref<Image> ImageManager::storeImage(Image&& image, const ImageMetadata& metadata) {
  return _allocationStrategy.transferResource(std::move(image), metadata);
}

}  // namespace graphics::vulkan
