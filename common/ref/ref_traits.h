#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

#include "common/util/resource_handles.h"

namespace common {

enum class RefType : uint8_t {
  Undefined,
  Buffer,
  Image,
  Sampler,
  VirtualAllocation,
  Framebuffer,
};

// What every resource of one RefType shares, whatever layer or backend owns it: the handle type,
// the capacity of one reference counter and a name for diagnostics. This is what makes
// common::Ref<RefType::Buffer> and the backend's Ref<Buffer> the same bits.
template <RefType type>
struct RefTypeTraits;

template <>
struct RefTypeTraits<RefType::Buffer> {
  using Handle = BufferHandle;
  static constexpr size_t maxCount = MAX_BUFFERS;
  static constexpr std::string_view name = "Buffer";
};

template <>
struct RefTypeTraits<RefType::Image> {
  using Handle = ImageHandle;
  static constexpr size_t maxCount = MAX_IMAGES;
  static constexpr std::string_view name = "Image";
};

template <>
struct RefTypeTraits<RefType::Sampler> {
  using Handle = SamplerHandle;
  static constexpr size_t maxCount = MAX_SAMPLERS;
  static constexpr std::string_view name = "Sampler";
};

template <>
struct RefTypeTraits<RefType::VirtualAllocation> {
  using Handle = VirtualAllocationHandle;
  static constexpr size_t maxCount = MAX_VIRTUAL_ALLOCATIONS;
  static constexpr std::string_view name = "VirtualAllocation";
};

template <>
struct RefTypeTraits<RefType::Framebuffer> {
  using Handle = FramebufferHandle;
  static constexpr size_t maxCount = MAX_FRAMEBUFFERS;
  static constexpr std::string_view name = "Framebuffer";
};

template <RefType type>
using RefHandle = typename RefTypeTraits<type>::Handle;

template <typename Resource>
struct ResourceTraits;

template <typename Resource>
inline constexpr RefType ErasedTypeOf = ResourceTraits<Resource>::erasedType;

template <typename Resource>
using HandleFor = RefHandle<ErasedTypeOf<Resource>>;

template <typename Resource>
inline constexpr size_t MAX_NUMBER_OF = RefTypeTraits<ErasedTypeOf<Resource>>::maxCount;

template <typename Resource>
inline constexpr std::string_view NAME_OF = RefTypeTraits<ErasedTypeOf<Resource>>::name;

template <typename Resource>
using MetadataFor = typename ResourceTraits<Resource>::Metadata;

template <typename Resource>
using HasherFor = typename ResourceTraits<Resource>::Hasher;

}  // namespace common
