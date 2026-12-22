#pragma once

#include "common/ref/ref.h"
#include "common/ref/ref_traits.h"
#include "graphics/vulkan/resource_manager/handle.h"
#include "graphics/vulkan/wrapper/framebuffer/framebuffer.h"
#include "graphics/vulkan/wrapper/memory_objects/buffer.h"
#include "graphics/vulkan/wrapper/memory_objects/image.h"
#include "graphics/vulkan/wrapper/sampler/sampler.h"

namespace graphics::vulkan {

template <typename Resource>
using Ref = common::ResourceRef<Resource>;

template <typename Resource>
using WeakRef = common::WeakResourceRef<Resource>;

// Fails if the compiler stops applying the empty-base optimisation to the Vulkan accessors.
static_assert(sizeof(Ref<Buffer>) == sizeof(common::Ref<common::RefType::Buffer>));
static_assert(sizeof(WeakRef<Buffer>) == sizeof(common::Ref<common::RefType::Buffer>));

static_assert(sizeof(Ref<Image>) == sizeof(common::Ref<common::RefType::Image>));
static_assert(sizeof(WeakRef<Image>) == sizeof(common::Ref<common::RefType::Image>));

static_assert(sizeof(Ref<Sampler>) == sizeof(common::Ref<common::RefType::Sampler>));
static_assert(sizeof(WeakRef<Sampler>) == sizeof(common::Ref<common::RefType::Sampler>));

static_assert(sizeof(Ref<Framebuffer>) == sizeof(common::Ref<common::RefType::Framebuffer>));
static_assert(sizeof(WeakRef<Framebuffer>) == sizeof(common::Ref<common::RefType::Framebuffer>));

}  // namespace graphics::vulkan
