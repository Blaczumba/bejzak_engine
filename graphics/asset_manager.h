#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <span>
#include <string>
#include <tuple>
#include <vector>

#include "common/buffer/index_buffer_lib.h"
#include "common/buffer/vertex_buffer_lib.h"
#include "common/model_loader/image_loader/types.h"
#include "common/ref/ref.h"
#include "common/ref/ref_traits.h"
#include "lib/association_list/association_list.h"
#include "lib/buffer/buffer.h"

namespace graphics {

class AssetManager {
public:
  enum class LoadState : uint8_t {
    PENDING = 0,
    PARTIAL,
    FINISHED
  };

  struct ImageData {
    common::Ref<common::RefType::Buffer> stagingBuffer;
    common::Ref<common::RefType::VirtualAllocation> virtualAllocation;
    uint32_t width;
    uint32_t height;
    uint32_t mipLevels;
    uint32_t layerCount;
    lib::Buffer<ImageSubresource> copyRegions;
    std::atomic<uint8_t> residentMips = 0;
    std::atomic<LoadState> loadState = LoadState::PENDING;
  };

  struct VertexData {
    lib::DynamicAssociationList<std::string,
                                std::tuple<common::Ref<common::RefType::Buffer>,
                                           common::Ref<common::RefType::VirtualAllocation>, size_t>>
        buffers;
    std::
        tuple<common::Ref<common::RefType::Buffer>, common::Ref<common::RefType::VirtualAllocation>>
            indexBuffer;
    common::IndexType indexType;
    std::atomic<LoadState> loadState = LoadState::PENDING;
  };

  virtual std::shared_ptr<const ImageData> loadImageAsync(
      std::function<std::tuple<ImageResource, OwnedImageData>(void)>&& imageFunction) = 0;

  virtual std::shared_ptr<const ImageData> loadImageAsync(
      std::shared_ptr<void> modelPtr, ImageResource&& imageResource) = 0;

  virtual std::shared_ptr<const VertexData> loadVertexDataInterleavingAsync(
      std::shared_ptr<void> modelPtr, std::span<const std::byte> indices,
      common::IndexType indexSize, std::vector<common::BufferDescription>&& bufferDescriptions) = 0;
};

void waitForAssetToLoad(const std::atomic<AssetManager::LoadState>& loadState);

void waitForAssetUntilChangesState(
    const std::atomic<AssetManager::LoadState>& loadState, AssetManager::LoadState unexpectedState);

void waitForAssetUntilReachesState(
    const std::atomic<AssetManager::LoadState>& loadState, AssetManager::LoadState expectedState);

}  // namespace graphics
