#pragma once

#include <cassert>
#include <cstdint>
#include <memory>
#include <tuple>
#include <utility>

#include "common/ref/ref_traits.h"
#include "common/ref/reference_counter.h"
#include "common/util/engine_exception.h"

// MSVC only applies the empty-base optimisation to more than one base when asked to.
#if defined(_MSC_VER)
  #define COMMON_REF_EMPTY_BASES __declspec(empty_bases)
#else
  #define COMMON_REF_EMPTY_BASES
#endif

namespace common {

template <typename Resource>
class WeakResourceRef;

// Type-erased owning reference: what the common layer stores and passes around.
template <RefType type>
class Ref {
public:
  using Counter = ReferenceCounterBase<type>;
  using Handle = RefHandle<type>;

  Ref() noexcept = default;

  Ref(Counter& counter, Handle handle) noexcept : _counter(&counter), _handle(handle) {
    _counter->incrementRefCount(_handle);
  }

  Ref(const Ref& other) noexcept : _counter(other._counter), _handle(other._handle) {
    if (_counter != nullptr) {
      _counter->incrementRefCount(_handle);
    }
  }

  Ref(Ref&& other) noexcept
    : _counter(std::exchange(other._counter, nullptr)), _handle(other._handle) {}

  Ref& operator=(const Ref& other) noexcept {
    if (other._counter != nullptr) {
      other._counter->incrementRefCount(other._handle);
    }
    replace(other._counter, other._handle);
    return *this;
  }

  Ref& operator=(Ref&& other) noexcept {
    Counter* const counter = std::exchange(other._counter, nullptr);
    replace(counter, other._handle);
    return *this;
  }

  ~Ref() {
    if (_counter != nullptr) {
      _counter->decrementRefCount(_handle);
    }
  }

  void reset() noexcept {
    replace(nullptr, Handle{});
  }

  explicit operator bool() const noexcept {
    return _counter != nullptr;
  }

  Counter* getReferenceCounter() const noexcept {
    return _counter;
  }

  uint32_t getHandle() const noexcept {
    return static_cast<uint32_t>(*_handle);
  }

protected:
  Counter* _counter = nullptr;
  Handle _handle{};

private:
  template <typename>
  friend class WeakResourceRef;

  void replace(Counter* counter, Handle handle) noexcept {
    Counter* const previousCounter = std::exchange(_counter, counter);
    const Handle previousHandle = std::exchange(_handle, handle);
    if (previousCounter != nullptr) {
      previousCounter->decrementRefCount(previousHandle);
    }
  }
};

namespace detail {

struct NoRefExtension {};

template <typename Resource, typename Self>
struct RefExtensionOf {
  using type = NoRefExtension;
};

template <typename Resource, typename Self>
requires requires { typename ResourceTraits<Resource>::template RefExtension<Self>; }
struct RefExtensionOf<Resource, Self> {
  using type = typename ResourceTraits<Resource>::template RefExtension<Self>;
};

template <typename Resource, typename Self>
using RefExtensionFor = typename RefExtensionOf<Resource, Self>::type;

template <typename Resource>
const ReferenceCounter<Resource>& typedCounter(
    const ReferenceCounterBase<ErasedTypeOf<Resource>>* counter) {
  assert(counter != nullptr && "Attempt to access a resource through a null reference");
  return static_cast<const ReferenceCounter<Resource>&>(*counter);
}

}  // namespace detail

// Typed owning reference (Ref<Buffer> in the Vulkan layer).
//
// It is a common::Ref<ErasedTypeOf<Resource>> plus typed accessors, with no extra state, so handing
// it to the common layer is a plain derived-to-base conversion and the way back is free too.
// Members a layer wants on top (e.g. getVkResource()) come from
// ResourceTraits<Resource>::RefExtension.
template <typename Resource>
class COMMON_REF_EMPTY_BASES ResourceRef
  : public detail::RefExtensionFor<Resource, ResourceRef<Resource>>,
    public Ref<ErasedTypeOf<Resource>> {
  using Base = Ref<ErasedTypeOf<Resource>>;

public:
  using Handle = HandleFor<Resource>;

  ResourceRef() noexcept = default;

  using Base::Base;

  ResourceRef(const Base& other) noexcept : Base(other) {}

  ResourceRef(Base&& other) noexcept : Base(std::move(other)) {}

  ResourceRef& operator=(const Base& other) noexcept {
    Base::operator=(other);
    return *this;
  }

  ResourceRef& operator=(Base&& other) noexcept {
    Base::operator=(std::move(other));
    return *this;
  }

  const Resource& operator*() const {
    return counter().getResource(this->_handle);
  }

  const Resource* operator->() const {
    return std::addressof(**this);
  }

  const MetadataFor<Resource>& getMetadata() const {
    return counter().getMetadata(this->_handle);
  }

  std::tuple<const Resource&, const MetadataFor<Resource>&> getResourceWithMetadata() const {
    return counter().getResourceWithMetadata(this->_handle);
  }

  Handle getHandle() const noexcept {
    return this->_handle;
  }

  ReferenceCounter<Resource>* getCounter() const noexcept {
    return static_cast<ReferenceCounter<Resource>*>(this->_counter);
  }

private:
  const ReferenceCounter<Resource>& counter() const {
    return detail::typedCounter<Resource>(this->_counter);
  }
};

template <typename Resource>
class [[nodiscard]] WeakResourceRef
  : public detail::RefExtensionFor<Resource, WeakResourceRef<Resource>> {
public:
  using Handle = HandleFor<Resource>;

  WeakResourceRef(const Ref<ErasedTypeOf<Resource>>& src) noexcept
    : _counter(src._counter), _handle(src._handle) {}

  WeakResourceRef(const WeakResourceRef&) = delete;

  WeakResourceRef(WeakResourceRef&&) = delete;

  WeakResourceRef& operator=(const WeakResourceRef&) = delete;

  WeakResourceRef& operator=(WeakResourceRef&&) = delete;

  const Resource& operator*() const {
    return counter().getResource(_handle);
  }

  const Resource* operator->() const {
    return std::addressof(**this);
  }

  const MetadataFor<Resource>& getMetadata() const {
    return counter().getMetadata(_handle);
  }

  std::tuple<const Resource&, const MetadataFor<Resource>&> getResourceWithMetadata() const {
    return counter().getResourceWithMetadata(_handle);
  }

  Handle getHandle() const noexcept {
    return _handle;
  }

  ReferenceCounter<Resource>* getCounter() const noexcept {
    return static_cast<ReferenceCounter<Resource>*>(_counter);
  }

private:
  const ReferenceCounter<Resource>& counter() const {
    return detail::typedCounter<Resource>(_counter);
  }

  ReferenceCounterBase<ErasedTypeOf<Resource>>* _counter;
  Handle _handle;
};

}  // namespace common
