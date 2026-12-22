#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <mutex>
#include <numeric>
#include <utility>
#include <vector>

#include "common/ref/ref.h"
#include "common/ref/ref_traits.h"
#include "common/ref/reference_counter.h"

namespace common {

template <typename Resource>
class ReferenceCounterWithMetadata : public ReferenceCounter<Resource> {
public:
  enum class Error : uint8_t {
    FREE_HANDLES_DEPLETED
  };

  ReferenceCounterWithMetadata();

  std::expected<ResourceRef<Resource>, Error> transferResource(
      Resource&& resource, const MetadataFor<Resource>& metadata);

  std::expected<ResourceRef<Resource>, Error> transferResource(
      Resource&& resource, MetadataFor<Resource>&& metadata);

  // Must be called when related Ref<Resource> is still alive.
  const MetadataFor<Resource>& getMetadata(HandleFor<Resource> handle) const override;

  size_t size() const;

protected:
  void onLastReferenceReleased(HandleFor<Resource> handle) override;

  std::array<MetadataFor<Resource>, MAX_NUMBER_OF<Resource>> _metadata;
  std::vector<HandleFor<Resource>> _freeHandles;  // TODO: Change to std::inplace_vector.

  mutable std::mutex _mutex;
};

template <typename Resource>
ReferenceCounterWithMetadata<Resource>::ReferenceCounterWithMetadata()
  : _freeHandles(MAX_NUMBER_OF<Resource>) {
  std::iota(_freeHandles.rbegin(), _freeHandles.rend(), HandleFor<Resource>(0));
}

template <typename Resource>
std::expected<ResourceRef<Resource>, typename ReferenceCounterWithMetadata<Resource>::Error>
ReferenceCounterWithMetadata<Resource>::transferResource(
    Resource&& resource, const MetadataFor<Resource>& metadata) {
  HandleFor<Resource> handle;
  {
    std::lock_guard lock(_mutex);
    if (_freeHandles.empty()) [[unlikely]] {
      return std::unexpected(Error::FREE_HANDLES_DEPLETED);
    }
    handle = _freeHandles.back();
    _freeHandles.pop_back();
  }
  this->_resources[*handle] = std::move(resource);
  _metadata[*handle] = metadata;
  return ResourceRef<Resource>(*this, handle);
}

template <typename Resource>
std::expected<ResourceRef<Resource>, typename ReferenceCounterWithMetadata<Resource>::Error>
ReferenceCounterWithMetadata<Resource>::transferResource(
    Resource&& resource, MetadataFor<Resource>&& metadata) {
  HandleFor<Resource> handle;
  {
    std::lock_guard lock(_mutex);
    if (_freeHandles.empty()) [[unlikely]] {
      return std::unexpected(Error::FREE_HANDLES_DEPLETED);
    }
    handle = _freeHandles.back();
    _freeHandles.pop_back();
  }
  this->_resources[*handle] = std::move(resource);
  _metadata[*handle] = std::move(metadata);
  return ResourceRef<Resource>(*this, handle);
}

template <typename Resource>
const MetadataFor<Resource>& ReferenceCounterWithMetadata<Resource>::getMetadata(
    HandleFor<Resource> handle) const {
  return _metadata[*handle];
}

template <typename Resource>
size_t ReferenceCounterWithMetadata<Resource>::size() const {
  std::lock_guard lock(_mutex);
  return MAX_NUMBER_OF<Resource> - _freeHandles.size();
}

template <typename Resource>
void ReferenceCounterWithMetadata<Resource>::onLastReferenceReleased(HandleFor<Resource> handle) {
  // Nothing can hand out a new reference to this handle any more, so no re-check is needed.
  Resource objectToBeDestroyed = std::move(this->_resources[*handle]);
  {
    std::lock_guard lock(_mutex);
    _freeHandles.push_back(handle);
  }
}

}  // namespace common
