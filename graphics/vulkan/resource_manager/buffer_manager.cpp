#include "graphics/vulkan/resource_manager/buffer_manager.h"

#include <utility>

#include "graphics/vulkan/resource_manager/ref.h"
#include "graphics/vulkan/wrapper/memory_objects/buffer.h"

namespace graphics::vulkan {

Ref<Buffer> BufferManager::storeBuffer(Buffer&& buffer, const BufferMetadata& metadata) {
  return _allocationStrategy.transferResource(std::move(buffer), metadata);
}

}  // namespace graphics::vulkan
