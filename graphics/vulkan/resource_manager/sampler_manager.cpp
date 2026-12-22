#include "sampler_manager.h"

#include <memory>

#include "graphics/vulkan/resource_manager/ref.h"
#include "graphics/vulkan/wrapper/logical_device/logical_device.h"
#include "graphics/vulkan/wrapper/sampler/sampler.h"

namespace graphics::vulkan {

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

}  // namespace graphics::vulkan
