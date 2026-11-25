#pragma once

#include <array>
#include <atomic>
#include <cstdint>
#include <tuple>

#include "common/ref/ref_traits.h"

// ThreadSanitizer does not model std::atomic_thread_fence and reports false races on the release
// path; under TSan the decrement uses acq_rel instead (same guarantees, slower on ARM).
#if defined(__SANITIZE_THREAD__)
  #define COMMON_REF_TSAN 1
#elif defined(__has_feature)
  #if __has_feature(thread_sanitizer)
    #define COMMON_REF_TSAN 1
  #endif
#endif

namespace common {

// Holds the reference counts of one RefType and is what common::Ref<type> points to.
//
// Counting is non-virtual and gets inlined into Ref: copying or dropping a Ref is a single atomic
// operation with no indirect call. Only the drop to zero dispatches to the concrete counter.
template <RefType type>
class ReferenceCounterBase {
public:
  using Handle = RefHandle<type>;

  ReferenceCounterBase(const ReferenceCounterBase&) = delete;

  ReferenceCounterBase& operator=(const ReferenceCounterBase&) = delete;

  virtual ~ReferenceCounterBase() = default;

  void incrementRefCount(Handle handle) noexcept {
    _refCounts[*handle].fetch_add(1, std::memory_order_relaxed);
  }

  void decrementRefCount(Handle handle) {
#ifdef COMMON_REF_TSAN
    if (_refCounts[*handle].fetch_sub(1, std::memory_order_acq_rel) != 1) {
      return;
    }
#else
    if (_refCounts[*handle].fetch_sub(1, std::memory_order_release) != 1) [[likely]] {
      return;
    }
    std::atomic_thread_fence(std::memory_order_acquire);
#endif
    onLastReferenceReleased(handle);
  }

protected:
  ReferenceCounterBase() = default;

  // Called once the count of `handle` reached zero. A counter that can hand out new references to
  // a live resource (a lookup, like ReferenceCounterWithHashing) must re-check useCount() under the
  // same lock as that lookup before destroying anything.
  virtual void onLastReferenceReleased(Handle handle) = 0;

  // Acquire: if the count was brought back to zero by another thread, its uses of the resource
  // must happen-before whatever the caller does next (destroying it).
  uint16_t useCount(Handle handle) const noexcept {
    return _refCounts[*handle].load(std::memory_order_acquire);
  }

private:
  std::array<std::atomic<uint16_t>, RefTypeTraits<type>::maxCount> _refCounts{};
};

// Typed access to a counter that stores `Resource` together with its metadata.
template <typename Resource>
class ReferenceCounter : public ReferenceCounterBase<ErasedTypeOf<Resource>> {
public:
  // Must be called when related Ref<Resource> is still alive.
  virtual const Resource& getResource(HandleFor<Resource> handle) const = 0;

  // Must be called when related Ref<Resource> is still alive.
  virtual const MetadataFor<Resource>& getMetadata(HandleFor<Resource> handle) const = 0;

  // Must be called when related Ref<Resource> is still alive.
  virtual std::tuple<const Resource&, const MetadataFor<Resource>&> getResourceWithMetadata(
      HandleFor<Resource> handle) const = 0;
};

}  // namespace common
