#pragma once

#include <array>
#include <condition_variable>
#include <format>
#include <functional>
#include <mutex>
#include <numeric>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

#include "common/ref/ref.h"
#include "common/ref/reference_counter.h"
#include "common/util/engine_exception.h"

namespace common {

template <typename Resource>
class ReferenceCounterWithHashing : public ReferenceCounter<Resource> {
public:
  ReferenceCounterWithHashing();

  // Returns the resource cached for `metadata`, or creates it with `factory(metadata)`.
  // The factory runs outside the lock; concurrent callers asking for the same metadata wait for it
  // and, if it throws, one of them retries the creation.
  template <typename Factory>
  ResourceRef<Resource> getOrCreateResource(
      const MetadataFor<Resource>& metadata, Factory&& factory);

  // Must be called when related Ref<Resource> is still alive.
  const Resource& getResource(HandleFor<Resource> handle) const override;

  // Must be called when related Ref<Resource> is still alive.
  const MetadataFor<Resource>& getMetadata(HandleFor<Resource> handle) const override;

  // Must be called when related Ref<Resource> is still alive.
  std::tuple<const Resource&, const MetadataFor<Resource>&> getResourceWithMetadata(
      HandleFor<Resource> handle) const override;

protected:
  void onLastReferenceReleased(HandleFor<Resource> handle) override;

  struct Entry {
    Resource resource;
    // Key of the live cache slot; nullptr while the handle is free or being created.
    const MetadataFor<Resource>* metadata = nullptr;
  };

  struct CacheSlot {
    HandleFor<Resource> handle;
    bool ready = false;
  };

  std::array<Entry, MAX_NUMBER_OF<Resource>> _entries;
  std::vector<HandleFor<Resource>> _freeHandles;  // TODO: Change to std::inplace_vector.

  std::unordered_map<MetadataFor<Resource>, CacheSlot, HasherFor<Resource>> _collisionMap;

  std::condition_variable _creationDone;
  mutable std::mutex _mutex;
};

template <typename Resource>
ReferenceCounterWithHashing<Resource>::ReferenceCounterWithHashing()
  : _freeHandles(MAX_NUMBER_OF<Resource>) {
  std::iota(_freeHandles.rbegin(), _freeHandles.rend(), HandleFor<Resource>(0));
}

template <typename Resource>
template <typename Factory>
ResourceRef<Resource> ReferenceCounterWithHashing<Resource>::getOrCreateResource(
    const MetadataFor<Resource>& metadata, Factory&& factory) {
  HandleFor<Resource> handle;
  const MetadataFor<Resource>* metadataPtr;
  bool* readyPtr;

  {
    std::unique_lock lock(_mutex);

    auto [it, inserted] = _collisionMap.try_emplace(metadata);
    while (!inserted && !it->second.ready) {
      _creationDone.wait(lock);
      std::tie(it, inserted) = _collisionMap.try_emplace(metadata);
    }

    if (!inserted) [[likely]] {
      return ResourceRef<Resource>(*this, it->second.handle);
    }

    if (_freeHandles.empty()) [[unlikely]] {
      _collisionMap.erase(it);
      throw EngineException(
          std::format("No free handles available for {} creation.", NAME_OF<Resource>));
    }

    handle = _freeHandles.back();
    _freeHandles.pop_back();
    it->second.handle = handle;
    metadataPtr = &it->first;
    readyPtr = &it->second.ready;
  }

  Resource created = [&]() -> Resource {
    try {
      return std::invoke(factory, metadata);
    } catch (...) {
      // Give the slot back, otherwise waiters for this metadata would block forever.
      {
        std::lock_guard lock(_mutex);
        _collisionMap.erase(*metadataPtr);
        _freeHandles.push_back(handle);
      }
      _creationDone.notify_all();
      throw;
    }
  }();

  ResourceRef<Resource> ref;
  {
    std::lock_guard lock(_mutex);
    _entries[*handle] = Entry{std::move(created), metadataPtr};
    *readyPtr = true;
    // Counted before unlocking: otherwise a concurrent hit could take the count to 1 and back to 0
    // and destroy the resource before we hold our reference.
    ref = ResourceRef<Resource>(*this, handle);
  }

  _creationDone.notify_all();
  return ref;
}

template <typename Resource>
const Resource& ReferenceCounterWithHashing<Resource>::getResource(
    HandleFor<Resource> handle) const {
  return _entries[*handle].resource;
}

template <typename Resource>
const MetadataFor<Resource>& ReferenceCounterWithHashing<Resource>::getMetadata(
    HandleFor<Resource> handle) const {
  return *_entries[*handle].metadata;
}

template <typename Resource>
std::tuple<const Resource&, const MetadataFor<Resource>&>
ReferenceCounterWithHashing<Resource>::getResourceWithMetadata(HandleFor<Resource> handle) const {
  const Entry& entry = _entries[*handle];
  return {entry.resource, *entry.metadata};
}

template <typename Resource>
void ReferenceCounterWithHashing<Resource>::onLastReferenceReleased(HandleFor<Resource> handle) {
  Resource objectToBeDestroyed;  // Destroyed after the lock is released.
  {
    std::lock_guard lock(_mutex);

    Entry& entry = _entries[*handle];
    // Resurrection guard: getOrCreateResource() handed out a new reference after the count hit
    // zero. A null metadata means a concurrent release that went through such a resurrection and
    // back to zero has already destroyed the resource.
    if (this->useCount(handle) != 0 || entry.metadata == nullptr) [[unlikely]] {
      return;
    }

    objectToBeDestroyed = std::move(entry.resource);
    _collisionMap.erase(*std::exchange(entry.metadata, nullptr));
    _freeHandles.push_back(handle);
  }
}

}  // namespace common
