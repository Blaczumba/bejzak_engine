#pragma once

#include "common/ref/allocation_strategy.h"
#include "vulkan/resource_manager/ref.h"
#include "vulkan/wrapper/logical_device/logical_device.h"
#include "vulkan/wrapper/memory_objects/buffer.h"

class BufferManager final {
public:
  BufferManager() = default;

  ~BufferManager() = default;

  Ref<Buffer> storeBuffer(Buffer&& buffer, const BufferMetadata& metadata);

private:
  common::AllocationStrategy<Buffer, common::AllocationPolicy::POOL_BASED> _allocationStrategy;
};
