#pragma once

#include "common/ref/allocation_strategy.h"
#include "graphics/vulkan/resource_manager/ref.h"
#include "graphics/vulkan/wrapper/memory_objects/buffer.h"

namespace graphics::vulkan {

class BufferManager final {
public:
  BufferManager() = default;

  ~BufferManager() = default;

  Ref<Buffer> storeBuffer(Buffer&& buffer, const BufferMetadata& metadata);

private:
  common::AllocationStrategy<Buffer, common::AllocationPolicy::POOL_BASED> _allocationStrategy;
};

}  // namespace graphics::vulkan
