#include "sampler_manager.h"

#include "vulkan/resource_manager/reference_counter_with_hashing.h"
#include "vulkan/wrapper/sampler/sampler.h"

std::unique_ptr<SamplerManager> SamplerManager::create() {
  return std::unique_ptr<SamplerManager>(new SamplerManager());
}

Ref<Sampler> SamplerManager::getOrCreateSampler(
    const LogicalDevice& logicalDevice, const SamplerMetadata& metadata) {
  return getOrCreateResource(metadata, [&logicalDevice](const SamplerMetadata& m) {
    return SamplerBuilder()
        .withFlags(m.flags)
        .withMinMagFilter(m.minFilter, m.magFilter)
        .withMipmapMode(m.mipmapMode)
        .withAddressMode(m.addressModeU, m.addressModeV, m.addressModeW)
        .withMipLodBias(m.mipLodBias)
        .withMaxAnisotropy(m.maxAnisotropy)
        .withCompareOp(m.compareOp)
        .withLodRange(m.minLod, m.maxLod)
        .withBorderColor(m.borderColor)
        .withUnnormalizedCoordinates(m.unnormalizedCoordinates)
        .buildSampler(logicalDevice);
  });
}
