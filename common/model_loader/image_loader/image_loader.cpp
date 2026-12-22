#include "image_loader.h"

#define STB_IMAGE_IMPLEMENTATION
#include <cstddef>
#include <cstdint>
#include <format>
#include <ktx.h>
#include <span>
#include <stb_image/stb_image.h>
#include <stdexcept>
#include <string_view>
#include <tuple>
#include <utility>

#include "common/model_loader/image_loader/types.h"
#include "lib/buffer/buffer.h"

std::tuple<ImageResource, OwnedImageData> loadImageStbi(std::span<const std::byte> imageData) {
  int width, height, channels;
  stbi_uc* pixels = stbi_load_from_memory(
      reinterpret_cast<const stbi_uc*>(imageData.data()), static_cast<int>(imageData.size()),
      &width, &height, &channels, STBI_rgb_alpha);
  if (!pixels) [[unlikely]] {
    throw std::runtime_error("Failed to load image file (stbi).");
  }

  return std::make_tuple(
      ImageResource{
        .width = static_cast<uint32_t>(width),
        .height = static_cast<uint32_t>(height),
        .mipLevels = 1,
        .layerCount = 1,
        .subresources = {ImageSubresource{
          .layerCount = 1,
          .width = static_cast<uint32_t>(width),
          .height = static_cast<uint32_t>(height),
          .depth = 1,
        }},
        .data = pixels,
        .size = static_cast<uint32_t>(4 * width * height)},
      StbUniquePtr(pixels));
}

std::tuple<ImageResource, OwnedImageData> loadImageKtx(std::span<const std::byte> imageData) {
  ktxTexture* ktxTexture;
  if (ktxResult result = ktxTexture_CreateFromMemory(
          reinterpret_cast<const ktx_uint8_t*>(imageData.data()), imageData.size(),
          KTX_TEXTURE_CREATE_LOAD_IMAGE_DATA_BIT, &ktxTexture);
      result != KTX_SUCCESS) [[unlikely]] {
    throw std::runtime_error("Failed to load image file (ktx).");
  }

  ImageResource image{
    .width = ktxTexture->baseWidth,
    .height = ktxTexture->baseHeight,
    .mipLevels = ktxTexture->numLevels,
    .layerCount = ktxTexture->numFaces,
    .subresources = lib::Buffer<ImageSubresource>(ktxTexture->numLevels * ktxTexture->numFaces),
    .data = ktxTexture->pData,
    .size = ktxTexture->dataSize};

  for (uint32_t face = 0, index = 0; face < image.layerCount; face++) {
    for (uint32_t level = 0; level < image.mipLevels; level++, index++) {
      ktx_size_t offset;
      if (ktxResult result = ktxTexture_GetImageOffset(ktxTexture, level, 0, face, &offset);
          result != KTX_SUCCESS) [[unlikely]] {
        ktxTexture_Destroy(ktxTexture);
        throw std::runtime_error(
            std::format("Failed to get image offset for level: {}, face: {} (ktx).", level, face));
      }

      image.subresources[index] = ImageSubresource{
        .offset = offset,
        .mipLevel = level,
        .baseArrayLayer = face,
        .layerCount = 1,
        .width = image.width >> level,
        .height = image.height >> level,
        .depth = 1,
      };
    }
  }
  return std::make_tuple(std::move(image), KtxUniquePtr(ktxTexture));
}

std::tuple<ImageResource, OwnedImageData> loadImage(
    std::span<const std::byte> imageData, std::string_view filePath) {
  if (filePath.ends_with(".ktx") || filePath.ends_with(".ktx2")) {
    return loadImageKtx(imageData);
  } else {
    return loadImageStbi(imageData);
  }
}
