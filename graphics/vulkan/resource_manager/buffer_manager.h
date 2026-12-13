#pragma once

#include "common/ref/allocation_strategy.h"
#include "graphics/vulkan/resource_manager/ref.h"
#include "graphics/vulkan/wrapper/logical_device/logical_device.h"
#include "graphics/vulkan/wrapper/memory_objects/buffer.h"

class BufferManager final {
public:
  BufferManager() = default;

  ~BufferManager() = default;

  Ref<Buffer> storeBuffer(Buffer&& buffer, const BufferMetadata& metadata);

private:
  common::AllocationStrategy<Buffer, common::AllocationPolicy::POOL_BASED> _allocationStrategy;
};
