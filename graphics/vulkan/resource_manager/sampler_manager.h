#pragma once

#include "common/ref/reference_counter_with_metadata_hashing.h"
#include "common/util/resource_handles.h"
#include "graphics/vulkan/resource_manager/hasher.h"
#include "graphics/vulkan/resource_manager/ref.h"
#include "graphics/vulkan/wrapper/logical_device/logical_device.h"
#include "graphics/vulkan/wrapper/sampler/sampler.h"

class SamplerManager final : public common::ReferenceCounterWithMetadataHashing<Sampler> {
  SamplerManager() = default;

public:
  static std::unique_ptr<SamplerManager> create();

  ~SamplerManager() = default;

  Ref<Sampler> getOrCreateSampler(
      const LogicalDevice& logicalDevice, const SamplerMetadata& metadata);
};
