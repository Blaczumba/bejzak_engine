#pragma once

#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <thread>
#include <tuple>
#include <vector>

#include "common/abstractions/asset_manager.h"
#include "common/buffer/index_buffer_lib.h"
#include "common/buffer/vertex_buffer_lib.h"
#include "common/model_loader/image_loader/types.h"
#include "common/ref/allocation_strategy.h"
#include "graphics/vulkan/resource_manager/buffer_manager.h"
#include "graphics/vulkan/resource_manager/ref.h"
#include "graphics/vulkan/wrapper/logical_device/logical_device.h"
#include "graphics/vulkan/wrapper/memory_allocator/allocation.h"
#include "graphics/vulkan/wrapper/memory_objects/buffer.h"
#include "lib/buffer/buffer.h"

namespace graphics::vulkan {

class AssetManager : public common::AssetManager {
  struct ThreadData {
    std::thread thread;
    struct BufferBlock {
      Ref<Buffer> stagingBuffer;
      VirtualBlock virtualBlock;
    };
    std::deque<BufferBlock> bufferBlocks;  // We want pointer stability.
    std::optional<BufferBlock> blockToBeReclaimed;
    common::AllocationStrategy<VirtualAllocation, common::AllocationPolicy::POOL_BASED>
        virtualAllocationStrategy;
  };

  AssetManager(const LogicalDevice& logicalDevice, BufferManager& bufferManager,
               uint8_t threadCount, size_t size);

  void doWork(uint8_t threadIndex);

  void cleanVirtualBlocks(ThreadData& threadData);

public:
  static std::unique_ptr<AssetManager> create(
      const LogicalDevice& logicalDevice, BufferManager& bufferManager);

  ~AssetManager();

  std::shared_ptr<const common::AssetManager::ImageData> loadImageAsync(
      std::function<std::tuple<ImageResource, OwnedImageData>(void)>&& imageFunction) override;

  std::shared_ptr<const common::AssetManager::ImageData> loadImageAsync(
      std::shared_ptr<void> modelPtr, ImageResource&& imageResource) override;

  std::shared_ptr<const common::AssetManager::VertexData> loadVertexDataInterleavingAsync(
      std::shared_ptr<void> modelPtr, std::span<const std::byte> indices,
      common::IndexType indexSize,
      std::vector<common::BufferDescription>&& bufferDescriptions) override;

private:
  std::tuple<Ref<Buffer>, Ref<VirtualAllocation>, VirtualAllocationMetadata> allocate(
      ThreadData& threadData, size_t size, size_t alignment, size_t blockSize);

  const LogicalDevice& _logicalDevice;
  BufferManager& _bufferManager;
  lib::Buffer<ThreadData> _threads;
  const size_t _bufferSize;
  const size_t _alignment;

  std::mutex _mutex;
  std::condition_variable _conditionVariable;
  std::vector<std::function<void(ThreadData&, size_t, size_t)>> _tasks;
  bool _stop = false;
};

}  // namespace graphics::vulkan
