#include "graphics/vulkan/graphics_context/graphics_context.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <future>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <memory>
#include <optional>
#include <queue>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>
#include <vulkan/vulkan.h>

#include "common/abstractions/contexts.h"
#include "common/buffer/buffer_lib.h"
#include "common/entity_component_system/component/material.h"
#include "common/entity_component_system/component/mesh.h"
#include "common/entity_component_system/component/transform.h"
#include "common/entity_component_system/entity/entity.h"
#include "common/entity_component_system/registry/registry.h"
#include "common/model_loader/image_loader/image_loader.h"
#include "common/model_loader/model_loader.h"
#include "common/model_loader/obj_loader/obj_loader.h"
#include "common/model_loader/tiny_gltf_loader/tiny_gltf_loader.h"
#include "common/object/object.h"
#include "common/scene/octree.h"
#include "common/util/geometry.h"
#include "common/util/primitives.h"
#include "common/util/resource_handles.h"
#include "graphics/asset_manager.h"
#include "graphics/graphics_context.h"
#include "graphics/vulkan/graphics_context/graphics_context_lib.h"
#include "graphics/vulkan/graphics_context/presentation_plugin.h"
#include "graphics/vulkan/resource_manager/asset_manager.h"
#include "graphics/vulkan/resource_manager/bindless_descriptor_set_writer.h"
#include "graphics/vulkan/resource_manager/buffer_manager.h"
#include "graphics/vulkan/resource_manager/framebuffer_manager.h"
#include "graphics/vulkan/resource_manager/pipeline_manager.h"
#include "graphics/vulkan/resource_manager/ref.h"
#include "graphics/vulkan/resource_manager/sampler_manager.h"
#include "graphics/vulkan/wrapper/builders/command_buffer_begin_info_builder.h"
#include "graphics/vulkan/wrapper/builders/dependency_info_builder.h"
#include "graphics/vulkan/wrapper/builders/image_memory_barrier_builder.h"
#include "graphics/vulkan/wrapper/builders/submit_info_builder.h"
#include "graphics/vulkan/wrapper/builders/subpass_end_info_builder.h"
#include "graphics/vulkan/wrapper/command_buffer/command_buffer.h"
#include "graphics/vulkan/wrapper/command_buffer/single_time_command_buffer.h"
#include "graphics/vulkan/wrapper/debug_messenger/debug_messenger.h"
#include "graphics/vulkan/wrapper/descriptor_set/descriptor_pool.h"
#include "graphics/vulkan/wrapper/descriptor_set/descriptor_set.h"
#include "graphics/vulkan/wrapper/descriptor_set/descriptor_set_writer.h"
#include "graphics/vulkan/wrapper/framebuffer/framebuffer.h"
#include "graphics/vulkan/wrapper/instance/instance.h"
#include "graphics/vulkan/wrapper/logical_device/logical_device.h"
#include "graphics/vulkan/wrapper/memory_allocator/allocation.h"
#include "graphics/vulkan/wrapper/memory_objects/buffer.h"
#include "graphics/vulkan/wrapper/memory_objects/image.h"
#include "graphics/vulkan/wrapper/memory_objects/memory_objects_lib.h"
#include "graphics/vulkan/wrapper/physical_device/physical_device.h"
#include "graphics/vulkan/wrapper/render_pass/render_pass.h"
#include "graphics/vulkan/wrapper/sampler/sampler.h"
#include "graphics/vulkan/wrapper/synchronization/fence.h"
#include "graphics/vulkan/wrapper/util/check.h"
#include "graphics/vulkan/wrapper/util/index_buffer_util.h"
#include "lib/bitwise.h"
#include "lib/buffer/buffer.h"
#include "presentation/present_resources.h"
#include "presentation_graphics_communication/presentation_graphics_communication.h"

#define GCONTEXT_TEMPLATE template <bool SYNCED_OUTSIDE>
#define GCONTEXT_CLASS    GraphicsContext<SYNCED_OUTSIDE>::

namespace graphics::vulkan {

namespace {

Ref<Buffer> copyStagingToGpuBuffer(const LogicalDevice& logicalDevice, BufferManager* bufferManager,
                                   const VkCommandBuffer commandBuffer, Ref<Buffer> bufferRef,
                                   Ref<VirtualAllocation> allocationRef, VkBufferUsageFlags usage) {
  auto [buffer, metadata] =
      BufferBuilder()
          .withUsage(VK_BUFFER_USAGE_TRANSFER_DST_BIT | usage)
          .withSize(allocationRef.getMetadata().size)
          .buildVertexInputBufferWithMetadata(logicalDevice);
  copyBufferToBuffer(commandBuffer, bufferRef.getVkResource(), buffer.getVkBuffer(),
                     allocationRef.getMetadata().offset, 0, allocationRef.getMetadata().size);
  return bufferManager->storeBuffer(std::move(buffer), metadata);
}

std::tuple<Image, ImageMetadata> createSkybox(
    const LogicalDevice& logicalDevice, const CommandBuffer& commandBuffer,
    const AssetManager::ImageData& imageData, VkFormat format);

std::tuple<Image, ImageMetadata> createCubemap(
    const LogicalDevice& logicalDevice, const CommandBuffer& commandBuffer,
    VkImageAspectFlags aspect, VkFormat format, VkImageUsageFlags additionalUsage);

std::tuple<Image, ImageMetadata> createShadowmap(
    const LogicalDevice& logicalDevice, const CommandBuffer& commandBuffer, uint32_t width,
    uint32_t height, VkFormat format);

std::tuple<Image, ImageMetadata> createTexture2D(
    const LogicalDevice& logicalDevice, const CommandBuffer& commandBuffer,
    const AssetManager::ImageData& imageData, VkFormat format, float samplerAnisotropy);

std::tuple<Image, ImageMetadata> createAttachment(
    const LogicalDevice& logicalDevice, VkFormat format, VkSampleCountFlagBits samples,
    VkExtent2D extent, uint32_t numLayers, VkImageAspectFlags aspect, VkImageUsageFlags usage,
    VkImageCreateFlags flags = {});

lib::Buffer<VkBufferImageCopy> fillImageWithCsfDistribution(
    uint32_t width, uint32_t height, uint32_t numLayers, const Buffer& buffer,
    const BufferMetadata& bufferMetadata) {
  lib::Buffer<std::byte> copyBuffer(width * height * 2, std::byte{0});

  // Center of the image (or you can substitute these with your eye-gaze pixelX / pixelY)
  const float centerX = static_cast<float>(width) * 0.5f;
  const float centerY = static_cast<float>(height) * 0.5f;
  const float maxRadius = std::sqrt(centerX * centerX + centerY * centerY);

  for (uint32_t h = 0; h < height; ++h) {
    for (uint32_t w = 0; w < width; ++w) {
      // Calculate distance from the center point
      float dx = static_cast<float>(w) - centerX;
      float dy = static_cast<float>(h) - centerY;
      float distance = std::sqrt(dx * dx + dy * dy);

      // Normalize distance to a [0, 1] range based on max possible distance
      float t = std::clamp(distance / maxRadius, 0.0f, 1.0f);

      // Map to density value: 255 at the center, dropping off toward the edges
      // (Adjust the 0.85 multiplier to control how fast the periphery drops in quality)
      uint8_t density = static_cast<uint8_t>(255.0f * (1.0f - t * 0.99f));
      density = std::max(density, static_cast<uint8_t>(1));  // Ensure minimum quality > 0

      size_t index = (h * width + w) * 2;
      copyBuffer[index] = static_cast<std::byte>(4);
      copyBuffer[index + 1] = static_cast<std::byte>(4);

      if (distance < 10) {
        copyBuffer[index] = static_cast<std::byte>(255);
        copyBuffer[index + 1] = static_cast<std::byte>(255);
      }
    }
  }
  std::memcpy(bufferMetadata.mappedMemory, copyBuffer.data(), copyBuffer.size());
  lib::Buffer<VkBufferImageCopy> imageCopy(numLayers);
  for (uint32_t layer = 0; layer < imageCopy.size(); layer++) {
    imageCopy[layer] = VkBufferImageCopy{
      .imageSubresource = {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                           .mipLevel = 0,
                           .baseArrayLayer = layer,
                           .layerCount = 1},
      .imageExtent = {width, height, 1},
    };
  }
  return imageCopy;
}

int alignOffset(int value, uint32_t granularity) {
  if (granularity <= 1) {
    return value;
  }
  return (value + static_cast<int>(granularity) / 2) / static_cast<int>(granularity)
         * static_cast<int>(granularity);
};

}  // namespace

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS setup() {
  std::vector<common::AssetData> sponzaData =
      common::LoadGltfFromFile(*_assetManager, _fileLoader, MODELS_PATH "sponza/scene.gltf");

  createDescriptorSets();
  createEnvMappingResources();
  createShadowResources();
  createGraphicsPipelines();
  createCommandBuffers();
  createSyncObjects();
  // TODO: switch.
  if (_extendedFeatures.fragmentShadingRateModifier.getSelectedFeature()
      == AttachmentBasedFragmentShadingRateModifier::SupportedFeature::
          FRAGMENT_DENSITY_MAP_OFFSET) {
    loadObjects(sponzaData, _fdmOffsetProgram.graphicsPipelineHandle);
  } else {
    loadObjects(sponzaData, _fsrProgram.graphicsPipelineHandle);
  }

  {
    SingleTimeCommandBuffer handle(*_singleTimeCommandPool);
    const VkCommandBuffer commandBuffer = handle.getVkCommandBuffer();

    std::string cubeFileContents = _fileLoader.loadFileToString(MODELS_PATH "cube.obj");
    common::AssetData cubeData = common::loadObj(*_assetManager, "cube.obj", cubeFileContents);
    graphics::waitForAssetToLoad(cubeData.vertexData->loadState);
    cubeData.diffuseTexture = {
      _assetManager->loadImageAsync([this]() {
        static constexpr std::string_view filePath = TEXTURES_PATH "cubemap_yokohama_rgba.ktx";
        return loadImage(_fileLoader.loadFileToBuffer(filePath), filePath);
      }),
      TEXTURES_PATH "cubemap_yokohama_rgba.ktx"};
    graphics::waitForAssetToLoad(cubeData.diffuseTexture.imageData->loadState);
    auto [skyboxImage, skyboxMetadata] = createSkybox(
        *_logicalDevice, handle, *cubeData.diffuseTexture.imageData, VK_FORMAT_R8G8B8A8_SRGB);
    _skyboxEntity = loadObject(
        commandBuffer, cubeData, PipelineHandle(0), std::move(skyboxImage), skyboxMetadata);

    // std::string razielFileContents = _fileLoader.loadFileToString(MODELS_PATH "Raziel.obj");
    // common::VertexData razielData =
    //     common::loadObj(*_assetManager, "Raziel.obj", razielFileContents);
    // razielData.model =
    //     glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f))
    //     * glm::scale(glm::mat4(1.0f), glm::vec3(3.0f, 3.0f, 3.0f));
    // razielData.diffuseTexture = {
    //   _assetManager->loadImageAsync(TEXTURES_PATH "Raziel.png"), TEXTURES_PATH "Raziel.png"};
    // const AssetManager::ImageData& razielImageData =
    //     _assetManager->getImageData(razielData.diffuseTexture.ID);

    // Texture razielTexture =
    //     createTexture2D(*_logicalDevice, commandBuffer, razielImageData,
    //     VK_FORMAT_R8G8B8A8_SRGB,
    //                     _physicalDevice->getMaxSamplerAnisotropy());
    //_razielEntity = loadObject(commandBuffer, razielData, _blinnPhongTesselationPipelineHandle,
    //                            std::move(razielTexture));
    //_objects.push_back(Object("Raziel", _razielEntity));
  }

  createOctreeScene();
  {
    SingleTimeCommandBuffer handle(*_singleTimeCommandPool);
    recordShadowCommandBuffer(handle);
    recordEnvMappingCommandBuffer(handle);
  }
}

GCONTEXT_TEMPLATE
Entity GCONTEXT_CLASS loadObject(
    VkCommandBuffer commandBuffer, const common::AssetData& cubeData, PipelineHandle pipelineHandle,
    Image&& image, const ImageMetadata& metadata) {
  Entity entity = _registry.createEntity();
  Ref<Sampler> samplerRef = _samplerManager->getOrCreateSampler(
      *_logicalDevice, SamplerBuilder()
                           .withMaxAnisotropy(_physicalDevice->getMaxSamplerAnisotropy())
                           .buildMetadata());
  VkImageView view = image.getVkImageView();
  Ref<Image> imageRef = _imageManager.storeImage(std::move(image), metadata);
  _registry.addComponent<MaterialComponent>(
      entity,
      MaterialComponent{.diffuse = _bindlessWriter->writeTexture(
                            imageRef, samplerRef, view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL),
                        .pipelineHandle = pipelineHandle});
  Ref<Buffer> vertexBufferRef;
  Ref<VirtualAllocation> virtualAllocationRef;
  std::tie(vertexBufferRef, virtualAllocationRef, std::ignore) =
      cubeData.vertexData->buffers.at("P");
  MeshComponent msh = {
    .aabb = createAABBfromVertices(
        std::span(reinterpret_cast<glm::vec3*>(vertexBufferRef.getMetadata().mappedMemory
                                               + virtualAllocationRef.getMetadata().offset),
                  virtualAllocationRef.getMetadata().size / sizeof(glm::vec3)),
        glm::mat4(1.0f))};
  Ref<Buffer> pBufferRef;
  Ref<VirtualAllocation> pVirtualAllocationRef;
  std::tie(pBufferRef, pVirtualAllocationRef, std::ignore) = cubeData.vertexData->buffers.at("P");
  msh.vertexBufferPrimitiveHandle = copyStagingToGpuBuffer(
      *_logicalDevice, &_bufferManager, commandBuffer, pBufferRef, pVirtualAllocationRef,
      VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
  Ref<Buffer> ptnBufferRef;
  Ref<VirtualAllocation> ptnVirtualAllocationRef;
  std::tie(ptnBufferRef, ptnVirtualAllocationRef, std::ignore) =
      cubeData.vertexData->buffers.at("PTN");
  msh.vertexBufferHandle = copyStagingToGpuBuffer(
      *_logicalDevice, &_bufferManager, commandBuffer, ptnBufferRef, ptnVirtualAllocationRef,
      VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
  Ref<Buffer> indexBufferRef;
  Ref<VirtualAllocation> indexVirtualAllocationRef;
  std::tie(indexBufferRef, indexVirtualAllocationRef) = cubeData.vertexData->indexBuffer;
  msh.indexBufferHandle = copyStagingToGpuBuffer(
      *_logicalDevice, &_bufferManager, commandBuffer, indexBufferRef, indexVirtualAllocationRef,
      VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
  msh.indexType = internal::convertIndexTypeToVkIndexType(cubeData.vertexData->indexType);
  _registry.addComponent(entity, std::move(msh));
  _registry.addComponent(entity, TransformComponent{.model = cubeData.model});
  return entity;
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS createDescriptorSets() {
  // If VR presentation is enabled then multiply times 2 otherwise times 1.
  const uint32_t size =
      _logicalDevice->getPhysicalDevice().getMemoryAlignment(sizeof(UniformBufferCamera));
  {
    auto [buffer, metadata] =
        BufferBuilder()
            .withUsage(VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT)
            .withSize(_communicationLayer.getNumLayers() * MAX_FRAMES_IN_FLIGHT * size)
            .buildUniformBufferWithMetadata(*_logicalDevice);
    _dynamicUniformBuffersCamera = _bufferManager.storeBuffer(std::move(buffer), metadata);
  }

  _dynamicDescriptorSetWriter.storeDynamicBuffer(
      _dynamicUniformBuffersCamera.getVkResource(),
      _dynamicUniformBuffersCamera.getMetadata().usage, size, _communicationLayer.getNumLayers());
  _dynamicDescriptorSetWriter.writeDescriptorSet(
      _logicalDevice->getVkDevice(), _dynamicDescriptorSet.getVkDescriptorSet());

  {
    auto [buffer, metadata] =
        BufferBuilder()
            .withUsage(VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT)
            .withSize(sizeof(UniformBufferLight))
            .buildUniformBufferWithMetadata(*_logicalDevice);
    _lightHandle = _bindlessWriter->writeBuffer(
        _bufferManager.storeBuffer(std::move(buffer), metadata), metadata.usage, metadata.size);

    //    _ubLight.pos = glm::vec3(15.1891f, 2.66408f, -0.841221f);
    _ubLight.pos = glm::vec3(-6.35149f, 1.81116f, 0.0902f);
    _ubLight.projView = glm::perspective(glm::radians(120.0f), 1.0f, 0.1f, 40.0f);
    _ubLight.projView[1][1] = -_ubLight.projView[1][1];
    _ubLight.projView =
        _ubLight.projView
        //                        * glm::lookAt(_ubLight.pos,
        //                        glm::vec3(-3.82383f, 3.66503f, 1.30751f),
        * glm::lookAt(_ubLight.pos, glm::vec3(0.0f, 1.0f, -1.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    common::copyObject(metadata.getMappedMemoryAsSpan(), _ubLight);
    _lightBuffer = std::move(buffer);
  }
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS createEnvMappingResources() {
  // First pass for rendering the environment map.
  // const float samplerAnisotropy = _physicalDevice->getMaxSamplerAnisotropy();
  //{
  //  SingleTimeCommandBuffer handle(*_singleTimeCommandPool);

  //  _envMappingAttachments = createCubemap(
  //      *_logicalDevice, handle.getVkCommandBuffer(), VK_IMAGE_ASPECT_COLOR_BIT,
  //      VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT, samplerAnisotropy);
  //  _envMappingAttachments[1] = createCubemap(
  //      *_logicalDevice, handle.getVkCommandBuffer(), VK_IMAGE_ASPECT_DEPTH_BIT,
  //      VK_FORMAT_D16_UNORM, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, samplerAnisotropy);
  //}

  //_envMappingAttachmentLayout.addColorAttachment(
  //    VK_FORMAT_R8G8B8A8_SRGB, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_STORE);
  //_envMappingAttachmentLayout.addDepthAttachment(
  //    VK_FORMAT_D16_UNORM, VK_ATTACHMENT_STORE_OP_DONT_CARE);

  // RenderpassBuilder renderpassBuilder(_envMappingAttachmentLayout);
  // renderpassBuilder.createSubpass().addOutputAttachment(0).addOutputAttachment(1);
  //_envMappingRenderPass =
  //     renderpassBuilder.withMultiView({0b111111}, {0b111111})
  //         .addDependency(
  //             VK_SUBPASS_EXTERNAL, 0,
  //             VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
  //                 | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
  //             VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
  //             VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
  //             VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
  //                 | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
  //             VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
  //             VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT)
  //         .build(*_logicalDevice);

  // auto [framebuffer, metadata] =
  //     createFramebufferFromTextures(_envMappingRenderPass, _envMappingAttachments);
  //_envMappingFramebuffer = _framebufferAttachmentManager->storeFramebuffer(
  //     std::move(framebuffer), metadata, {});  // TODO: pass proper attachments

  // const glm::vec3 pos = glm::vec3(0.0f, 2.0f, 0.0f);
  // glm::mat4 proj = glm::perspective(glm::radians(90.0f), 1.0f, 0.1f, 50.0f);

  // struct {
  //   alignas(16) glm::mat4 projView[6];
  //   alignas(16) glm::vec3 viewPos;
  //   alignas(16) glm::mat4 lightProjView;
  //   alignas(16) glm::vec3 lightPos;
  // } const faceTransform = {
  //   .projView =
  //       {
  //                  proj * glm::lookAt(pos, pos + glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f,
  //                  -1.0f, 0.0f)), proj * glm::lookAt(pos, pos + glm::vec3(-1.0f, 0.0f, 0.0f),
  //                  glm::vec3(0.0f, -1.0f, 0.0f)), proj * glm::lookAt(pos, pos +
  //                  glm::vec3(0.0f, 1.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f)), proj *
  //                  glm::lookAt(pos, pos + glm::vec3(0.0f, -1.0f, 0.0f), glm::vec3(0.0f, 0.0f,
  //                  -1.0f)), proj * glm::lookAt(pos, pos + glm::vec3(0.0f, 0.0f, 1.0f),
  //                  glm::vec3(0.0f, -1.0f, 0.0f)), proj * glm::lookAt(pos, pos + glm::vec3(0.0f,
  //                  0.0f, -1.0f), glm::vec3(0.0f, -1.0f, 0.0f)),
  //                  },
  //   .viewPos = pos,
  //   .lightProjView = _ubLight.projView,
  //   .lightPos = _ubLight.pos
  // };

  // TODO:
  //_envMappingUniformBuffer = Buffer::createUniformBuffer(*_logicalDevice, sizeof(faceTransform));
  // common::copyData(_envMappingUniformBuffer.getMappedMemory(), 0, faceTransform);
  //_envMappingHandle = _bindlessWriter->writeBuffer(_envMappingUniformBuffer);
  // Sampler sampler = SamplerBuilder().withAnisotropy(samplerAnisotropy).build(*_logicalDevice);
  //_envMappingTextureHandle = _bindlessWriter->writeTexture(
  //    _envMappingAttachments[0].getVkImageView(), _envMappingAttachments[0].getVkImageLayout(),
  //    sampler.getVkSampler());
  //_samplerManager->transferSampler(std::move(sampler));
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS createShadowResources() {
  VkImageView view;
  {
    // TODO: Should not be in this function.
    SingleTimeCommandBuffer handle(*_singleTimeCommandPool);
    auto [image, metadata] =
        createShadowmap(*_logicalDevice, handle, 1024 * 2, 1024 * 2, VK_FORMAT_D32_SFLOAT);
    view = image.getVkImageView();
    _shadowMapRef = _imageManager.storeImage(std::move(image), metadata);
  }
  Ref<Sampler> samplerRef = _samplerManager->getOrCreateSampler(
      *_logicalDevice,
      SamplerBuilder()
          .withCompareOp(VK_COMPARE_OP_LESS_OR_EQUAL)
          .withAddressMode(
              VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER,
              VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER)
          .withMinMagFilter(VK_FILTER_LINEAR, VK_FILTER_LINEAR)
          .withBorderColor(VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE)
          .buildMetadata());
  _shadowHandle = _bindlessWriter->writeTexture(
      _shadowMapRef, samplerRef, view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
  _shadowAttachmentLayout.addShadowAttachment(
      VK_FORMAT_D32_SFLOAT, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

  RenderpassBuilder builder(_shadowAttachmentLayout);
  builder.createSubpass().addOutputAttachment(0);
  _shadowRenderPass = builder.build(*_logicalDevice);
  const VkExtent3D& shadowMapExtent = _shadowMapRef.getMetadata().imageExtent;
  auto [framebuffer, framebufferMetadata] =
      FramebufferBuilder()
          .addAttachment(view)
          .withExtent(shadowMapExtent.width, shadowMapExtent.height)
          .buildFramebufferWithMetadata(_shadowRenderPass);
  _shadowFramebuffer = _framebufferManager.storeFramebuffer(
      std::move(framebuffer), framebufferMetadata, {&_shadowMapRef, 1});
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS createGraphicsPipelines() {
  //_graphicsTesselationPipelineHandle = _pipelineManager->createPbrTesselationProgram(
  //    _renderPass, _attachmentLayout, MULTIVIEW_PRESENTATION);
  //_blinnPhongTesselationPipelineHandle = _pipelineManager->createBlinnPhongTesselationProgram(
  //    _renderPass, _attachmentLayout, MULTIVIEW_PRESENTATION);
  //_graphicsTesselationPipeline =
  //_pipelineManager->getPipeline(_graphicsTesselationPipelineHandle); _phongEnvMappingPipeline =
  //    _pipelineManager->getPipeline(_pipelineManager->createEnvMappingProgram(
  //        _renderPass, _attachmentLayout, MULTIVIEW_PRESENTATION));
  _shadowPipeline = _pipelineManager->getPipeline(
      _pipelineManager->createShadowProgram(_shadowRenderPass, _shadowAttachmentLayout));
  //_envMappingPipeline =
  //_pipelineManager->getPipeline(_pipelineManager->createPbrEnvMappingProgram(
  //    _envMappingRenderPass, _envMappingAttachmentLayout));
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS createCommandBuffers() {
  for (int i = 0; i <= MAX_THREADS_IN_POOL; i++) {
    _commandPools[i] =
        CommandPoolBuilder()
            .withFlags(VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT)
            .withQueueFamilyIndex(_physicalDevice->getQueueFamilyIndices().universalFamily)
            .build(*_logicalDevice);
  }
  _primaryCommandBuffer =
      _commandPools[MAX_THREADS_IN_POOL]->createCommandBuffers<MAX_FRAMES_IN_FLIGHT>(
          VK_COMMAND_BUFFER_LEVEL_PRIMARY);
  for (int i = 0; i < MAX_THREADS_IN_POOL; i++) {
    _secondaryCommandBuffers[i] = _commandPools[i]->createCommandBuffers<MAX_FRAMES_IN_FLIGHT>(
        VK_COMMAND_BUFFER_LEVEL_SECONDARY);
  }
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS createSyncObjects() {
  for (Fence& fence : _frameFences) {
    fence = FenceBuilder().build(*_logicalDevice, VK_FENCE_CREATE_SIGNALED_BIT);
  }
}

GCONTEXT_TEMPLATE
std::tuple<UniformTextureHandle, ImageHandle> GCONTEXT_CLASS getOrLoadTexture(
    std::unordered_map<uint64_t, std::pair<UniformTextureHandle, ImageHandle>>& textureCache,
    const AssetManager::ImageData& imageData, VkFormat format, const CommandBuffer& commandBuffer,
    float maxSamplerAnisotropy, Ref<Sampler>& samplerRef) {
  graphics::waitForAssetToLoad(imageData.loadState);
  auto [it, inserted] = textureCache.try_emplace(
      (static_cast<uint64_t>(imageData.stagingBuffer.getHandle()) << 32)
      | imageData.virtualAllocation.getHandle());

  if (!inserted) {
    return it->second;
  }

  auto [image, metadata] =
      createTexture2D(*_logicalDevice, commandBuffer, imageData, format, maxSamplerAnisotropy);
  VkImageView view = image.getVkImageView();
  Ref<Image> imageRef = _imageManager.storeImage(std::move(image), metadata);
  UniformTextureHandle handle = _bindlessWriter->writeTexture(
      imageRef, samplerRef, view, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

  const auto result = std::make_tuple(handle, imageRef.getHandle());
  it->second = result;

  return result;
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS loadObjects(
    std::span<const common::AssetData> sceneData, PipelineHandle pipelineHandle) {
  const float maxSamplerAnisotropy = _physicalDevice->getMaxSamplerAnisotropy();

  std::unordered_map<uint64_t, std::pair<UniformTextureHandle, ImageHandle>> textureCache;
  textureCache.reserve(sceneData.size());
  SingleTimeCommandBuffer handle(*_singleTimeCommandPool);
  VkCommandBuffer commandBuffer = handle.getVkCommandBuffer();
  Ref<Sampler> samplerRef = _samplerManager->getOrCreateSampler(
      *_logicalDevice, SamplerBuilder()
                           .withMaxAnisotropy(_physicalDevice->getMaxSamplerAnisotropy())
                           .withLodRange(0.0f, VK_LOD_CLAMP_NONE)
                           .buildMetadata());

  for (const common::AssetData& sceneObject : sceneData) {
    const auto [diffuseHandle, diffuseTextureIndex] =
        getOrLoadTexture(textureCache, *sceneObject.diffuseTexture.imageData,
                         VK_FORMAT_R8G8B8A8_SRGB, handle, maxSamplerAnisotropy, samplerRef);

    const auto [normalHandle, normalTextureIndex] =
        getOrLoadTexture(textureCache, *sceneObject.normalTexture.imageData,
                         VK_FORMAT_R8G8B8A8_UNORM, handle, maxSamplerAnisotropy, samplerRef);

    const auto [metallicRoughnessHandle, metallicRoughnessTextureIndex] =
        getOrLoadTexture(textureCache, *sceneObject.metallicRoughnessTexture.imageData,
                         VK_FORMAT_R8G8B8A8_UNORM, handle, maxSamplerAnisotropy, samplerRef);

    Entity e = _registry.createEntity();
    _objects.emplace_back("", e);
    _registry.addComponent<MaterialComponent>(
        e, MaterialComponent{diffuseHandle, normalHandle, metallicRoughnessHandle, pipelineHandle});
    MeshComponent msh;
    const AssetManager::VertexData& vData = *sceneObject.vertexData;
    graphics::waitForAssetToLoad(vData.loadState);
    Ref<Buffer> ptntBufferRef;
    Ref<VirtualAllocation> ptntVirtualAllocationRef;
    std::tie(ptntBufferRef, ptntVirtualAllocationRef, std::ignore) = vData.buffers.at("PTNT");
    msh.vertexBufferHandle = copyStagingToGpuBuffer(
        *_logicalDevice, &_bufferManager, commandBuffer, ptntBufferRef, ptntVirtualAllocationRef,
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    Ref<Buffer> pBufferRef;
    Ref<VirtualAllocation> pVirtualAllocationRef;
    std::tie(pBufferRef, pVirtualAllocationRef, std::ignore) = vData.buffers.at("P");
    msh.vertexBufferPrimitiveHandle = copyStagingToGpuBuffer(
        *_logicalDevice, &_bufferManager, commandBuffer, pBufferRef, pVirtualAllocationRef,
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    msh.aabb = createAABBfromVertices(
        std::span(reinterpret_cast<glm::vec3*>(pBufferRef.getMetadata().mappedMemory
                                               + pVirtualAllocationRef.getMetadata().offset),
                  pVirtualAllocationRef.getMetadata().size / sizeof(glm::vec3)),
        sceneObject.model);
    Ref<Buffer> indexBufferRef;
    Ref<VirtualAllocation> indexVirtualAllocationRef;
    std::tie(indexBufferRef, indexVirtualAllocationRef) = vData.indexBuffer;
    msh.indexBufferHandle = copyStagingToGpuBuffer(
        *_logicalDevice, &_bufferManager, commandBuffer, indexBufferRef, indexVirtualAllocationRef,
        VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
    msh.indexType = internal::convertIndexTypeToVkIndexType(vData.indexType);

    _registry.addComponent<MeshComponent>(e, std::move(msh));

    TransformComponent trsf;
    trsf.model = sceneObject.model;
    _registry.addComponent<TransformComponent>(e, std::move(trsf));
  }
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS createOctreeScene() {
  if (_objects.empty()) {
    return;
  }

  AABB sceneAABB = _registry.getComponent<MeshComponent>(_objects[0].getEntity()).aabb;

  for (int i = 1; i < _objects.size(); ++i) {
    sceneAABB.extend(_registry.getComponent<MeshComponent>(_objects[i].getEntity()).aabb);
  }
  _octree = std::make_unique<Octree>(sceneAABB);

  for (const Object& object : _objects) {
    _octree->addObject(&object, _registry.getComponent<MeshComponent>(object.getEntity()).aabb);
  }
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS recordShadowCommandBuffer(const CommandBuffer& commandBuffer) {
  const FramebufferMetadata& metadata = _shadowFramebuffer.getMetadata();
  commandBuffer.setVieport({
    VkViewport{.width = static_cast<float>(metadata.extent.width),
               .height = static_cast<float>(metadata.extent.height),
               .minDepth = 0.0f,
               .maxDepth = 1.0f}
  });
  const VkExtent2D extent{metadata.extent.width, metadata.extent.height};
  commandBuffer.setScissor({VkRect2D{.extent = extent}});

  commandBuffer.beginRenderPass(
      VK_SUBPASS_CONTENTS_INLINE, _shadowFramebuffer.getVkResource(), extent,
      _shadowRenderPass.getVkRenderPass(), _shadowAttachmentLayout.getVkClearValues());

  commandBuffer.bindPipeline(
      _shadowPipeline->getVkPipelineBindPoint(), _shadowPipeline->getVkPipeline());

  PushConstantsShadow pc = {.lightProjView = _ubLight.projView};

  for (const Object& object : _objects) {
    const MeshComponent& meshComponent = _registry.getComponent<MeshComponent>(object.getEntity());
    const TransformComponent& transformComponent =
        _registry.getComponent<TransformComponent>(object.getEntity());

    pc.model = transformComponent.model;
    commandBuffer.pushConstants(_shadowPipeline->getVkPipelineLayout(),
                                _shadowPipeline->getPushConstantVkShaderStageFlags(),
                                std::span(reinterpret_cast<const std::byte*>(&pc), sizeof(pc)));

    commandBuffer.bindVertexBuffers(
        {WeakRef<Buffer>(meshComponent.vertexBufferPrimitiveHandle).getVkResource()}, {0});

    commandBuffer.bindIndexBuffer(
        WeakRef<Buffer>(meshComponent.indexBufferHandle).getVkResource(), meshComponent.indexType);
    commandBuffer.drawIndexed(WeakRef<Buffer>(meshComponent.indexBufferHandle).getMetadata().size
                                  / getIndexSize(meshComponent.indexType),
                              1);
  }
  commandBuffer.endRenderPass();
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS recordEnvMappingCommandBuffer(const CommandBuffer& commandBuffer) {
  // const VkExtent2D extent = _envMappingAttachments[0].getVkExtent2D();
  // commandBuffer.setVieport({
  //   VkViewport{.width = static_cast<float>(extent.width),
  //              .height = static_cast<float>(extent.height),
  //              .minDepth = 0.0f,
  //              .maxDepth = 1.0f}
  // });
  // commandBuffer.setScissor({VkRect2D{.extent = extent}});

  // const Framebuffer& framebuffer =
  //     _framebufferAttachmentManager->getFramebuffer(_envMappingFramebuffer);
  // commandBuffer.beginRenderPass(VK_SUBPASS_CONTENTS_INLINE, framebuffer, extent,
  //                               _envMappingAttachmentLayout.getVkClearValues());

  // commandBuffer.bindPipeline(
  //     _envMappingPipeline->getVkPipelineBindPoint(), _envMappingPipeline->getVkPipeline());

  // commandBuffer.bindDescriptorSets(
  //     _envMappingPipeline->getVkPipelineBindPoint(), _envMappingPipeline->getVkPipelineLayout(),
  //     {_bindlessDescriptorSet.getVkDescriptorSet()});

  // for (const Object& object : _objects) {
  //   const MeshComponent& meshComponent =
  //   _registry.getComponent<MeshComponent>(object.getEntity()); const TransformComponent&
  //   transformComponent =
  //       _registry.getComponent<TransformComponent>(object.getEntity());
  //   const MaterialComponent& materialComponent =
  //       _registry.getComponent<MaterialComponent>(object.getEntity());

  //  const PushConstantsModelDescriptorHandles32Bit pc = {
  //    .model = transformComponent.model,
  //    .descriptorHandles = {static_cast<uint32_t>(*_envMappingHandle),
  //                          static_cast<uint32_t>(*materialComponent.diffuse),
  //                          static_cast<uint32_t>(*materialComponent.normal),
  //                          static_cast<uint32_t>(*materialComponent.metallicRoughness),
  //                          static_cast<uint32_t>(*_shadowHandle)}
  //  };
  //  commandBuffer.pushConstants(_envMappingPipeline->getVkPipelineLayout(),
  //                              _envMappingPipeline->getPushConstantVkShaderStageFlags(),
  //                              std::span(reinterpret_cast<const std::byte*>(&pc), sizeof(pc)));

  //  commandBuffer.bindVertexBuffers(
  //      {_gpuBufferManager->getBuffer(meshComponent.vertexBufferHandle).buffer.getVkBuffer()},
  //      {0});

  //  const auto& [indexBuffer, indexBufferMetadata] =
  //      _gpuBufferManager->getBuffer(meshComponent.indexBufferHandle);
  //  commandBuffer.bindIndexBuffer(indexBuffer.getVkBuffer(), meshComponent.indexType);
  //  commandBuffer.drawIndexed(indexBufferMetadata.size / getIndexSize(meshComponent.indexType),
  //  1);
  //}
  // commandBuffer.endRenderPass();
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS updateUniformBuffer(uint32_t currentFrame) {
  UniformBufferCamera _ubCamera;
  std::span<const common::CameraContext> cameraContexts = _communicationLayer.getCameraContexts();
  // TODO: Switch to std::views::enumerate.
  for (size_t i = 0; i < cameraContexts.size(); i++) {
    const common::CameraContext& cameraContext = cameraContexts[i];
    _ubCamera.view = cameraContext.view;
    _ubCamera.proj = cameraContext.proj;
    _ubCamera.pos = cameraContext.position;
    _ubCamera.viewDir = cameraContext.viewDir;
    common::copyObject(
        _dynamicUniformBuffersCamera.getMetadata().getMappedMemoryAsSpan(), _ubCamera,
        (cameraContexts.size() * currentFrame + i)
            * _physicalDevice->getMemoryAlignment(sizeof(_ubCamera)));
  }
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS recordOctreeSecondaryCommandBuffer(
    const CommandBuffer& commandBuffer, const OctreeNode* rootNode,
    std::span<const glm::vec4> planes, std::span<VkDescriptorSet> descriptorSets,
    std::span<uint32_t> dynamicUniformBufferOffsets) {
  if (!rootNode || !rootNode->getVolume().intersectsFrustum(planes)) {
    return;
  }

  std::optional<PipelineHandle> globalPipelineHandle;
  Pipeline* pipeline;
  static std::queue<const OctreeNode*> nodeQueue;  // Keep it static to preserve
  // capacity
  nodeQueue.push(rootNode);

  while (!nodeQueue.empty()) {
    const OctreeNode* node = nodeQueue.front();
    nodeQueue.pop();

    for (const Object* object : node->getObjects()) {
      const auto& materialComponent =
          _registry.getComponent<MaterialComponent>(object->getEntity());
      const auto& transformComponent =
          _registry.getComponent<TransformComponent>(object->getEntity());

      const PushConstantsModelDescriptorHandles32Bit pc = {
        .model = transformComponent.model,
        .descriptorHandles = {
                              static_cast<uint32_t>(*_lightHandle), static_cast<uint32_t>(*materialComponent.diffuse),
                              static_cast<uint32_t>(*materialComponent.normal),
                              static_cast<uint32_t>(*materialComponent.metallicRoughness),
                              static_cast<uint32_t>(*_shadowHandle)}
      };

      if (!globalPipelineHandle.has_value()
          || materialComponent.pipelineHandle != *globalPipelineHandle) {
        globalPipelineHandle = materialComponent.pipelineHandle;
        pipeline = _pipelineManager->getPipeline(*globalPipelineHandle);
        commandBuffer.bindPipeline(pipeline->getVkPipelineBindPoint(), pipeline->getVkPipeline());
        commandBuffer.bindDescriptorSets(
            pipeline->getVkPipelineBindPoint(), pipeline->getVkPipelineLayout(), descriptorSets, 0,
            dynamicUniformBufferOffsets);
      }
      commandBuffer.pushConstants(
          pipeline->getVkPipelineLayout(), pipeline->getPushConstantVkShaderStageFlags(),
          std::span(reinterpret_cast<const std::byte*>(&pc), sizeof(pc)));
      const auto& meshComponent = _registry.getComponent<MeshComponent>(object->getEntity());
      const VkBuffer vertexBuffers[] = {
        WeakRef<Buffer>(meshComponent.vertexBufferHandle).getVkResource()};
      static constexpr VkDeviceSize offsets[] = {0};
      commandBuffer.bindVertexBuffers(vertexBuffers, offsets);
      commandBuffer.bindIndexBuffer(
          WeakRef<Buffer>(meshComponent.indexBufferHandle).getVkResource(),
          meshComponent.indexType);
      vkCmdDrawIndexed(commandBuffer.getVkCommandBuffer(),
                       WeakRef<Buffer>(meshComponent.indexBufferHandle).getMetadata().size
                           / getIndexSize(meshComponent.indexType),
                       1, 0, 0, 0);
    }

    static constexpr OctreeNode::Subvolume options[] = {
      OctreeNode::Subvolume::LOWER_LEFT_BACK,  OctreeNode::Subvolume::LOWER_LEFT_FRONT,
      OctreeNode::Subvolume::LOWER_RIGHT_BACK, OctreeNode::Subvolume::LOWER_RIGHT_FRONT,
      OctreeNode::Subvolume::UPPER_LEFT_BACK,  OctreeNode::Subvolume::UPPER_LEFT_FRONT,
      OctreeNode::Subvolume::UPPER_RIGHT_BACK, OctreeNode::Subvolume::UPPER_RIGHT_FRONT};

    for (OctreeNode::Subvolume option : options) {
      const OctreeNode* childNode = node->getChild(option);
      if (childNode && childNode->getVolume().intersectsFrustum(planes)) {
        nodeQueue.push(childNode);
      }
    }
  }
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS recordCommandBuffer(
    const glm::mat4& cameraProj, const glm::mat4& cameraView, uint32_t imageIndex,
    std::pair<uint32_t, uint32_t> screenPos) {
  const CommandBuffer& primaryCommandBuffer = _primaryCommandBuffer[_currentFrame];
  primaryCommandBuffer.begin(CommandBufferBeginInfoNonOwningBuilder()
                                 .withFlags(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT)
                                 .build());

  primaryCommandBuffer.bindPipeline(_fsrProgram.fsrMapFillPipeline->getVkPipelineBindPoint(),
                                    _fsrProgram.fsrMapFillPipeline->getVkPipeline());
  primaryCommandBuffer.bindDescriptorSets(
      _fsrProgram.fsrMapFillPipeline->getVkPipelineBindPoint(),
      _fsrProgram.fsrMapFillPipeline->getVkPipelineLayout(),
      {_computeDescriptorSet.getVkDescriptorSet()});
  DependencyInfoBuilder dependencyInfoBuilder;
  auto [fragmentShadingVkImage, fragmentShadingMetadata] =
      _fsrProgram.fsrRef.getVkResourceWithMetadata();

  primaryCommandBuffer.pushConstants(
      _fsrProgram.fsrMapFillPipeline->getVkPipelineLayout(), VK_SHADER_STAGE_COMPUTE_BIT,
      std::span{reinterpret_cast<const std::byte*>(&screenPos), sizeof(screenPos)});
  primaryCommandBuffer.dispatchCompute(16, 16, fragmentShadingMetadata.arrayLayers);
  ImageMemoryBarrierBuilder& memoryBarrierBuilder =
      dependencyInfoBuilder.addImageMemoryBarrier()
          .withSrcMasks(VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_ACCESS_SHADER_WRITE_BIT)
          .withDstMasks(VK_PIPELINE_STAGE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR,
                        VK_ACCESS_FRAGMENT_SHADING_RATE_ATTACHMENT_READ_BIT_KHR)
          .withLayouts(
              VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_FRAGMENT_SHADING_RATE_ATTACHMENT_OPTIMAL_KHR)
          .withImage(fragmentShadingVkImage,
                     VkImageSubresourceRange{
                       .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                       .baseMipLevel = 0,
                       .levelCount = 1,
                       .baseArrayLayer = 0,
                       .layerCount = fragmentShadingMetadata.arrayLayers,
                     });
  primaryCommandBuffer.pipelineBarrier(dependencyInfoBuilder.build());

  const auto [framebuffer, framebufferMetadata] =
      _fsrProgram.framebuffers[imageIndex].getVkResourceWithMetadata();
  const auto& FramebufferMetadata = _fsrProgram.framebuffers[imageIndex].getMetadata();
  const VkViewport viewports[] = {
    VkViewport{.width = static_cast<float>(framebufferMetadata.extent.width),
               .height = static_cast<float>(framebufferMetadata.extent.height),
               .minDepth = 0.0f,
               .maxDepth = 1.0f}
  };
  const VkRect2D scissors[] = {VkRect2D{.extent = framebufferMetadata.extent}};
  primaryCommandBuffer.setVieport(viewports);
  primaryCommandBuffer.setScissor(scissors);
  primaryCommandBuffer.beginRenderPass(
      VK_SUBPASS_CONTENTS_SECONDARY_COMMAND_BUFFERS, framebuffer, framebufferMetadata.extent,
      _fsrProgram.renderPass.getVkRenderPass(), _fsrProgram.attachmentLayout.getVkClearValues());

  CommandBufferBeginInfoNonOwningBuilder beginInfoBuilder;
  beginInfoBuilder.withInheritenceInfo(_fsrProgram.renderPass.getVkRenderPass(), framebuffer, 0);
  static const bool viewportScissorInheritance =
      _physicalDevice->hasAvailableExtension(VK_NV_INHERITED_VIEWPORT_SCISSOR_EXTENSION_NAME);
  if (viewportScissorInheritance) [[likely]] {
    beginInfoBuilder.withViewportScissorInheritenceInfo(viewports);
  }

  std::future<void> futures[MAX_THREADS_IN_POOL];

  futures[0] = std::async(std::launch::async, [&]() -> void {
    const CommandBuffer& secondaryCommandBuffer = _secondaryCommandBuffers[0][_currentFrame];
    secondaryCommandBuffer.begin(
        beginInfoBuilder
            .withFlags(VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT
                       | VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT)
            .build());
    if (!viewportScissorInheritance) [[unlikely]] {
      secondaryCommandBuffer.setVieport(viewports);
      secondaryCommandBuffer.setScissor(scissors);
    }

    const OctreeNode* root = _octree->getRoot();
    const auto& planes = extractFrustumPlanes(cameraProj * cameraView);

    VkDescriptorSet descriptorSets[] = {
      _bindlessDescriptorSet.getVkDescriptorSet(), _dynamicDescriptorSet.getVkDescriptorSet()};

    if (_communicationLayer.isMultiviewEnabled()) {
      uint32_t dynamicUniformBufferOffsets[2];
      const uint32_t baseOffset = 2u * _currentFrame;
      _dynamicDescriptorSetWriter.getDynamicBufferSizesWithOffsets(
          dynamicUniformBufferOffsets, {baseOffset, baseOffset});
      recordOctreeSecondaryCommandBuffer(
          secondaryCommandBuffer, root, planes, descriptorSets, dynamicUniformBufferOffsets);
    } else {
      uint32_t dynamicUniformBufferOffset[1];
      _dynamicDescriptorSetWriter.getDynamicBufferSizesWithOffsets(
          dynamicUniformBufferOffset, {_currentFrame});
      recordOctreeSecondaryCommandBuffer(
          secondaryCommandBuffer, root, planes, descriptorSets, dynamicUniformBufferOffset);
    }

    CHECK_VKCMD(secondaryCommandBuffer.end(), "Failed to vkEndCommandBuffer.");
  });

  futures[1] = std::async(std::launch::async, [&]() -> void {
    // Skybox
    const CommandBuffer& secondaryCommandBuffer = _secondaryCommandBuffers[1][_currentFrame];
    secondaryCommandBuffer.begin(
        beginInfoBuilder
            .withFlags(VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT
                       | VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT)
            .build());
    if (!viewportScissorInheritance) [[unlikely]] {
      secondaryCommandBuffer.setVieport(viewports);
      secondaryCommandBuffer.setScissor(scissors);
    }

    secondaryCommandBuffer.bindPipeline(_fsrProgram.skyboxPipeline->getVkPipelineBindPoint(),
                                        _fsrProgram.skyboxPipeline->getVkPipeline());

    const MeshComponent& cubeMeshComponent = _registry.getComponent<MeshComponent>(_skyboxEntity);
    const MaterialComponent& cubeMaterialComponent =
        _registry.getComponent<MaterialComponent>(_skyboxEntity);
    const VkBuffer vertexBuffers[] = {
      WeakRef<Buffer>(cubeMeshComponent.vertexBufferPrimitiveHandle).getVkResource()};
    static constexpr VkDeviceSize offsets[] = {0};
    secondaryCommandBuffer.bindVertexBuffers(vertexBuffers, offsets);
    secondaryCommandBuffer.bindIndexBuffer(
        WeakRef<Buffer>(cubeMeshComponent.indexBufferHandle).getVkResource(),
        cubeMeshComponent.indexType);

    const PushConstantsSkybox pc = {
      .proj = cameraProj,
      .view = cameraView,
      .skyboxHandle = static_cast<uint32_t>(*cubeMaterialComponent.diffuse)};
    secondaryCommandBuffer.pushConstants(
        _fsrProgram.skyboxPipeline->getVkPipelineLayout(),
        _fsrProgram.skyboxPipeline->getPushConstantVkShaderStageFlags(),
        std::span(reinterpret_cast<const std::byte*>(&pc), sizeof(pc)));

    secondaryCommandBuffer.bindDescriptorSets(
        _fsrProgram.skyboxPipeline->getVkPipelineBindPoint(),
        _fsrProgram.skyboxPipeline->getVkPipelineLayout(),
        {_bindlessDescriptorSet.getVkDescriptorSet()});

    const auto& a = WeakRef<Buffer>(cubeMeshComponent.indexBufferHandle).getMetadata();

    secondaryCommandBuffer.drawIndexed(
        WeakRef<Buffer>(cubeMeshComponent.indexBufferHandle).getMetadata().size
            / getIndexSize(cubeMeshComponent.indexType),
        1);

    CHECK_VKCMD(secondaryCommandBuffer.end(), "Failed to vkEndCommandBuffer.");
  });

  std::for_each(std::begin(futures), std::end(futures), [](const std::future<void>& future) {
    future.wait();
  });

  const VkCommandBuffer secondaryCommandBuffers[] = {
    _secondaryCommandBuffers[0][_currentFrame].getVkCommandBuffer(),
    _secondaryCommandBuffers[1][_currentFrame].getVkCommandBuffer()};
  primaryCommandBuffer.executeSecondaryCommandBuffers(secondaryCommandBuffers);
  primaryCommandBuffer.endRenderPass();

  if (primaryCommandBuffer.end() != VK_SUCCESS) {
    throw std::runtime_error("failed to record command buffer!");
  }
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS recordCommandBufferFdmOffset(
    const glm::mat4& cameraProj, const glm::mat4& cameraView, uint32_t imageIndex,
    std::span<const std::pair<uint32_t, uint32_t>> screenPoses) {
  const CommandBuffer& primaryCommandBuffer = _primaryCommandBuffer[_currentFrame];
  primaryCommandBuffer.begin(CommandBufferBeginInfoNonOwningBuilder()
                                 .withFlags(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT)
                                 .build());

  const auto [framebuffer, framebufferMetadata] =
      _fdmOffsetProgram.offscreenFramebuffer.getVkResourceWithMetadata();
  const VkViewport viewports[] = {
    VkViewport{.width = static_cast<float>(framebufferMetadata.extent.width),
               .height = static_cast<float>(framebufferMetadata.extent.height),
               .minDepth = 0.0f,
               .maxDepth = 1.0f}
  };
  const VkRect2D scissors[] = {VkRect2D{.extent = framebufferMetadata.extent}};
  primaryCommandBuffer.setVieport(viewports);
  primaryCommandBuffer.setScissor(scissors);
  primaryCommandBuffer.beginRenderPass(
      VK_SUBPASS_CONTENTS_SECONDARY_COMMAND_BUFFERS, framebuffer, framebufferMetadata.extent,
      _fdmOffsetProgram.renderPass.getVkRenderPass(),
      _fdmOffsetProgram.attachmentLayout.getVkClearValues());

  CommandBufferBeginInfoNonOwningBuilder beginInfoBuilder;
  beginInfoBuilder
      .withInheritenceInfo(_fdmOffsetProgram.renderPass.getVkRenderPass(), framebuffer, 0)
      .withFlags(VK_COMMAND_BUFFER_USAGE_RENDER_PASS_CONTINUE_BIT
                 | VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT);
  static const bool viewportScissorInheritance =
      _physicalDevice->hasAvailableExtension(VK_NV_INHERITED_VIEWPORT_SCISSOR_EXTENSION_NAME);
  if (viewportScissorInheritance) [[likely]] {
    beginInfoBuilder.withViewportScissorInheritenceInfo(viewports);
  }

  std::future<void> futures[MAX_THREADS_IN_POOL];

  futures[0] = std::async(std::launch::async, [&]() -> void {
    const CommandBuffer& secondaryCommandBuffer = _secondaryCommandBuffers[0][_currentFrame];
    secondaryCommandBuffer.begin(beginInfoBuilder.build());
    if (!viewportScissorInheritance) [[unlikely]] {
      secondaryCommandBuffer.setVieport(viewports);
      secondaryCommandBuffer.setScissor(scissors);
    }

    const OctreeNode* root = _octree->getRoot();
    const auto& planes = extractFrustumPlanes(cameraProj * cameraView);

    VkDescriptorSet descriptorSets[] = {
      _bindlessDescriptorSet.getVkDescriptorSet(), _dynamicDescriptorSet.getVkDescriptorSet()};

    if (_communicationLayer.isMultiviewEnabled()) {
      uint32_t dynamicUniformBufferOffsets[2];
      const uint32_t baseOffset = 2u * _currentFrame;
      _dynamicDescriptorSetWriter.getDynamicBufferSizesWithOffsets(
          dynamicUniformBufferOffsets, {baseOffset, baseOffset});
      recordOctreeSecondaryCommandBuffer(
          secondaryCommandBuffer, root, planes, descriptorSets, dynamicUniformBufferOffsets);
    } else {
      uint32_t dynamicUniformBufferOffset[1];
      _dynamicDescriptorSetWriter.getDynamicBufferSizesWithOffsets(
          dynamicUniformBufferOffset, {_currentFrame});
      recordOctreeSecondaryCommandBuffer(
          secondaryCommandBuffer, root, planes, descriptorSets, dynamicUniformBufferOffset);
    }

    CHECK_VKCMD(secondaryCommandBuffer.end(), "Failed to vkEndCommandBuffer.");
  });

  futures[1] = std::async(std::launch::async, [&]() -> void {
    // Skybox
    const CommandBuffer& secondaryCommandBuffer = _secondaryCommandBuffers[1][_currentFrame];
    secondaryCommandBuffer.begin(beginInfoBuilder.build());
    if (!viewportScissorInheritance) [[unlikely]] {
      secondaryCommandBuffer.setVieport(viewports);
      secondaryCommandBuffer.setScissor(scissors);
    }

    secondaryCommandBuffer.bindPipeline(_fdmOffsetProgram.skyboxPipeline->getVkPipelineBindPoint(),
                                        _fdmOffsetProgram.skyboxPipeline->getVkPipeline());

    const MeshComponent& cubeMeshComponent = _registry.getComponent<MeshComponent>(_skyboxEntity);
    const MaterialComponent& cubeMaterialComponent =
        _registry.getComponent<MaterialComponent>(_skyboxEntity);
    const VkBuffer vertexBuffers[] = {
      WeakRef<Buffer>(cubeMeshComponent.vertexBufferPrimitiveHandle).getVkResource()};
    static constexpr VkDeviceSize offsets[] = {0};
    secondaryCommandBuffer.bindVertexBuffers(vertexBuffers, offsets);
    secondaryCommandBuffer.bindIndexBuffer(
        WeakRef<Buffer>(cubeMeshComponent.indexBufferHandle).getVkResource(),
        cubeMeshComponent.indexType);

    const PushConstantsSkybox pc = {
      .proj = cameraProj,
      .view = cameraView,
      .skyboxHandle = static_cast<uint32_t>(*cubeMaterialComponent.diffuse)};
    secondaryCommandBuffer.pushConstants(
        _fdmOffsetProgram.skyboxPipeline->getVkPipelineLayout(),
        _fdmOffsetProgram.skyboxPipeline->getPushConstantVkShaderStageFlags(),
        std::span(reinterpret_cast<const std::byte*>(&pc), sizeof(pc)));

    secondaryCommandBuffer.bindDescriptorSets(
        _fdmOffsetProgram.skyboxPipeline->getVkPipelineBindPoint(),
        _fdmOffsetProgram.skyboxPipeline->getVkPipelineLayout(),
        {_bindlessDescriptorSet.getVkDescriptorSet()});

    const auto& a = WeakRef<Buffer>(cubeMeshComponent.indexBufferHandle).getMetadata();

    secondaryCommandBuffer.drawIndexed(
        WeakRef<Buffer>(cubeMeshComponent.indexBufferHandle).getMetadata().size
            / getIndexSize(cubeMeshComponent.indexType),
        1);

    CHECK_VKCMD(secondaryCommandBuffer.end(), "Failed to vkEndCommandBuffer.");
  });

  std::for_each(std::begin(futures), std::end(futures), [](const std::future<void>& future) {
    future.wait();
  });

  const VkCommandBuffer secondaryCommandBuffers[] = {
    _secondaryCommandBuffers[0][_currentFrame].getVkCommandBuffer(),
    _secondaryCommandBuffers[1][_currentFrame].getVkCommandBuffer()};
  primaryCommandBuffer.executeSecondaryCommandBuffers(secondaryCommandBuffers);

  const ImageMetadata& fdmMetadata = _fdmOffsetProgram.fdmRef.getMetadata();
  const int32_t halfWidth = fdmMetadata.imageExtent.width * _fdmOffsetProgram.texelSize.width / 2;
  const int32_t halfHeight =
      fdmMetadata.imageExtent.height * _fdmOffsetProgram.texelSize.height / 2;
  const VkOffset2D offsets[2] = {
    VkOffset2D{alignOffset(static_cast<int32_t>(screenPoses[0].first) - halfWidth,
               _fdmOffsetProgram.granularity.width),
               alignOffset(static_cast<int32_t>(screenPoses[0].second) - halfHeight,
               _fdmOffsetProgram.granularity.height)},
    VkOffset2D{alignOffset(static_cast<int32_t>(screenPoses[1].first) - halfWidth,
               _fdmOffsetProgram.granularity.width),
               alignOffset(static_cast<int32_t>(screenPoses[1].second) - halfHeight,
               _fdmOffsetProgram.granularity.height)}
  };
  primaryCommandBuffer.endRenderPass(
      SubpassEndInfoNonOwningBuilder().withFragmentDensityMapOffsetEndInfo(offsets).build());

  // Passthrough Renderpass.
  const auto [passthroughFramebuffer, passthroughFramebufferMetadata] =
      _fdmOffsetProgram.framebuffers[imageIndex].getVkResourceWithMetadata();
  const VkViewport passthroughViewports[] = {
    VkViewport{.width = static_cast<float>(passthroughFramebufferMetadata.extent.width),
               .height = static_cast<float>(passthroughFramebufferMetadata.extent.height),
               .minDepth = 0.0f,
               .maxDepth = 1.0f}
  };
  const VkRect2D passthroughScissors[] = {
    VkRect2D{.extent = passthroughFramebufferMetadata.extent}};
  primaryCommandBuffer.setVieport(passthroughViewports);
  primaryCommandBuffer.setScissor(passthroughScissors);
  primaryCommandBuffer.beginRenderPass(
      VK_SUBPASS_CONTENTS_INLINE, passthroughFramebuffer, passthroughFramebufferMetadata.extent,
      _fdmOffsetProgram.passthroughRenderpass.getVkRenderPass(),
      _fdmOffsetProgram.passthroughLayout.getVkClearValues());

  primaryCommandBuffer.bindPipeline(_fdmOffsetProgram.passthroughPipeline->getVkPipelineBindPoint(),
                                    _fdmOffsetProgram.passthroughPipeline->getVkPipeline());
  primaryCommandBuffer.bindDescriptorSets(
      _fdmOffsetProgram.passthroughPipeline->getVkPipelineBindPoint(),
      _fdmOffsetProgram.passthroughPipeline->getVkPipelineLayout(),
      {_bindlessDescriptorSet.getVkDescriptorSet()});
  const PushConstantsModelDescriptorHandles32Bit passthroughPc = {
    .descriptorHandles = {static_cast<uint32_t>(*_fdmOffsetProgram.passthroughImageHandle)}};
  primaryCommandBuffer.pushConstants(
      _fdmOffsetProgram.passthroughPipeline->getVkPipelineLayout(),
      _fdmOffsetProgram.passthroughPipeline->getPushConstantVkShaderStageFlags(),
      std::span(reinterpret_cast<const std::byte*>(&passthroughPc), sizeof(passthroughPc)));
  primaryCommandBuffer.draw(3, 1);
  primaryCommandBuffer.endRenderPass();

  if (primaryCommandBuffer.end() != VK_SUCCESS) {
    throw std::runtime_error("failed to record command buffer!");
  }
}

GCONTEXT_TEMPLATE
GCONTEXT_CLASS GraphicsContext(
    std::shared_ptr<Instance> instance, std::shared_ptr<DebugMessenger> debugMessenger,
    std::shared_ptr<PhysicalDevice> physicalDevice, std::shared_ptr<LogicalDevice> logicalDevice,
    PhysicalDeviceOptionalExtendedFeatures extendedFeatures, const platform::FileLoader& fileLoader,
    engine::PresentationGraphicsCommunication& cummunicationLayer,
    std::shared_ptr<PresentationPlugin> presentationPlugin)
  : _instance(std::move(instance)), _debugMessenger(std::move(debugMessenger)),
    _physicalDevice(std::move(physicalDevice)), _logicalDevice(std::move(logicalDevice)),
    _extendedFeatures(std::move(extendedFeatures)), _fileLoader(fileLoader),
    _communicationLayer(cummunicationLayer), _presentationPlugin(std::move(presentationPlugin)) {
  _communicationLayer.setMultiview(
      _physicalDevice->hasAvailableExtension(VK_KHR_MULTIVIEW_EXTENSION_NAME));
  _singleTimeCommandPool =
      CommandPoolBuilder()
          .withFlags(VK_COMMAND_POOL_CREATE_TRANSIENT_BIT)
          .withQueueFamilyIndex(_physicalDevice->getQueueFamilyIndices().universalFamily)
          .build(*_logicalDevice);
  _assetManager = AssetManager::create(*_logicalDevice, _bufferManager);
  _samplerManager = SamplerManager::create();
  _pipelineManager = PipelineManager::create(fileLoader);

  {
    _bindlessDescriptorPool =
        DescriptorPoolBuilder()
            .withFlags(VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT)
            .build(*_logicalDevice, 1);
    const auto [layout, metadata] = _pipelineManager->getOrCreateBindlessLayout(*_logicalDevice);
    _bindlessDescriptorSet =
        _bindlessDescriptorPool
            ->createDesriptorSet(
                layout, internal::getDescriptorPoolSizesFromBindings(metadata.get().bindings))
            .value();
    _bindlessWriter = BindlessDescriptorSetWriter::create(_bindlessDescriptorSet);
  }

  {
    _descriptorPool =
        DescriptorPoolBuilder()
            .withPoolSizes({
              {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, 2},
              {VK_DESCRIPTOR_TYPE_STORAGE_IMAGE,          1}
    })
            .build(*_logicalDevice, 3);
    const auto [layout, metadata] = _pipelineManager->getOrCreateCameraLayout(
        *_logicalDevice, _communicationLayer.isMultiviewEnabled());
    _dynamicDescriptorSet =
        _descriptorPool
            ->createDesriptorSet(
                layout, internal::getDescriptorPoolSizesFromBindings(metadata.get().bindings))
            .value();
  }

  {
    const auto [layout, metadata] = _pipelineManager->getOrCreateComputeLayout(*_logicalDevice);
    _computeDescriptorSet =
        _descriptorPool
            ->createDesriptorSet(
                layout, internal::getDescriptorPoolSizesFromBindings(metadata.get().bindings))
            .value();
  }
}

GCONTEXT_TEMPLATE
std::unique_ptr<graphics::GraphicsContext> GCONTEXT_CLASS create(
    std::shared_ptr<Instance> instance, std::shared_ptr<DebugMessenger> debugMessenger,
    std::shared_ptr<PhysicalDevice> physicalDevice, std::shared_ptr<LogicalDevice> logicalDevice,
    PhysicalDeviceOptionalExtendedFeatures extendedFeatures, const platform::FileLoader& fileLoader,
    engine::PresentationGraphicsCommunication& communicationLayer,
    std::shared_ptr<PresentationPlugin> presentationPlugin) {
  return std::unique_ptr<GraphicsContext<SYNCED_OUTSIDE>>(new GraphicsContext<SYNCED_OUTSIDE>(
      std::move(instance), std::move(debugMessenger), std::move(physicalDevice),
      std::move(logicalDevice), std::move(extendedFeatures), std::move(fileLoader),
      communicationLayer, std::move(presentationPlugin)));
}

GCONTEXT_TEMPLATE
GCONTEXT_CLASS ~GraphicsContext() {
  for (const Fence& fence : _frameFences) {
    fence.wait();
  }
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS draw() {
  updateUniformBuffer(_currentFrame);

  // Consider reseting the pool periodically or set the flag.
  CHECK_VKCMD(_primaryCommandBuffer[_currentFrame].resetCommandBuffer(),
              "Failed to reset primary command buffer.");
  for (int i = 0; i < MAX_THREADS_IN_POOL; i++) {
    CHECK_VKCMD(_secondaryCommandBuffers[i][_currentFrame].resetCommandBuffer(),
                "Failed to reset secondary command buffer.");
  }

  CHECK_VKCMD(_frameFences[_currentFrame].reset(), "Failed to wait for fence.");

  const common::CameraContext& cameraContext = _communicationLayer.getCameraContexts()[0];
  const auto [screenx, screeny] = _communicationLayer.getScreenPoses()[0];
  if (_extendedFeatures.fragmentShadingRateModifier.getSelectedFeature()
      == AttachmentBasedFragmentShadingRateModifier::SupportedFeature::
          FRAGMENT_DENSITY_MAP_OFFSET) {
    recordCommandBufferFdmOffset(
        cameraContext.proj, cameraContext.view, _communicationLayer.getCurrentSwapchainImageIndex(),
        _communicationLayer.getScreenPoses());
  } else {
    recordCommandBuffer(cameraContext.proj, cameraContext.view,
                        _communicationLayer.getCurrentSwapchainImageIndex(), {screenx, screeny});
  }

  static SubmitInfoOwningBuilder submitInfoBuilder;
  if constexpr (!SYNCED_OUTSIDE) {
    _presentationPlugin->synchronizeSubmit(&submitInfoBuilder);
  }

  CHECK_VKCMD(submitInfoBuilder
                  .withCommandBuffers({_primaryCommandBuffer[_currentFrame].getVkCommandBuffer()})
                  .submitQueue(_logicalDevice->getUniversalVkQueue(),
                               _frameFences[_currentFrame].getVkFence()),
              "Failed to submit draw command buffer.");

  if (++_currentFrame == MAX_FRAMES_IN_FLIGHT) {
    _currentFrame = 0;
  }

  if constexpr (!SYNCED_OUTSIDE) {
    _presentationPlugin->setCurrentFrame(_currentFrame);
  }
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS initializeResources() {
  setup();
}

GCONTEXT_TEMPLATE
AssetManager* GCONTEXT_CLASS getAssetManager() {
  return _assetManager.get();
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS waitCompleteExecution() const {
  CHECK_VKCMD(_frameFences[_currentFrame].wait(), "Failed to wait on VkFence.");
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS createPresentingResourcesForFdmOffset(
    const presentation::PresentResources& presentResources) {
  static constexpr VkSampleCountFlagBits msaaSamples = VK_SAMPLE_COUNT_2_BIT;
  const VkFormat swapchainImageFormat = static_cast<VkFormat>(presentResources.imageFormat);
  const VkExtent2D extent = VkExtent2D{presentResources.width, presentResources.height};
  _fdmOffsetProgram.attachmentLayout = AttachmentLayout(msaaSamples);
  _fdmOffsetProgram.attachmentLayout.addColorResolveAttachment(swapchainImageFormat)
      .addColorAttachment(
          swapchainImageFormat, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE)
      .addDepthAttachment(VK_FORMAT_D24_UNORM_S8_UINT, VK_ATTACHMENT_STORE_OP_DONT_CARE)
      .addFragmentDensityMapOffsetAttachment();

  lib::Buffer<Ref<Image>> attachmentRefs;
  std::vector<VkImageView> attachmentViews;
  VkImageCreateFlags additionalFlags =
      VK_IMAGE_CREATE_FRAGMENT_DENSITY_MAP_OFFSET_BIT_QCOM | VK_IMAGE_CREATE_SUBSAMPLED_BIT_EXT;

  auto [resolveAttachment, resolveAttachmentMetadata] = createAttachment(
      *_logicalDevice, swapchainImageFormat, VK_SAMPLE_COUNT_1_BIT, extent,
      presentResources.numLayers, VK_IMAGE_ASPECT_COLOR_BIT,
      VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT, additionalFlags);
  VkImageView resolveView = resolveAttachment.getVkImageView();
  _fdmOffsetProgram.passthroughImageHandle = _bindlessWriter->writeTexture(
      _imageManager.storeImage(std::move(resolveAttachment), resolveAttachmentMetadata),
      _samplerManager->getOrCreateSampler(
          *_logicalDevice,
          SamplerBuilder()
              .withLodRange(0.0f, 0.0f)
              .withMipmapMode(VK_SAMPLER_MIPMAP_MODE_NEAREST)
              .withAddressMode(
                  VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE, VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE,
                  VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE)
              .withFlags(VK_SAMPLER_CREATE_SUBSAMPLED_BIT_EXT)
              .buildMetadata()),
      resolveView, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
  attachmentViews.push_back(resolveView);

  auto [colorAttachment, colorAttachmentMetadata] = createAttachment(
      *_logicalDevice, swapchainImageFormat, msaaSamples, extent, presentResources.numLayers,
      VK_IMAGE_ASPECT_COLOR_BIT,
      VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT,
      additionalFlags);
  attachmentViews.push_back(colorAttachment.getVkImageView());
  Ref<Image> collorAttachmentHandle =
      _imageManager.storeImage(std::move(colorAttachment), colorAttachmentMetadata);

  auto [depthAtachment, depthAtachmentMetadata] = createAttachment(
      *_logicalDevice, VK_FORMAT_D24_UNORM_S8_UINT, msaaSamples, extent, presentResources.numLayers,
      VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT,
      VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT,
      additionalFlags);
  attachmentViews.push_back(depthAtachment.getVkImageView());
  Ref<Image> depthAttachmentHandle =
      _imageManager.storeImage(std::move(depthAtachment), depthAtachmentMetadata);

  const VkPhysicalDeviceFragmentDensityMapPropertiesEXT fdmProperties =
      _physicalDevice->getFragmentDensityMapProperties();
  auto [fdmImage, fdmImageMetadata] =
      ImageBuilder()
          .withFormat(VK_FORMAT_R8G8_UNORM)
          .withNumSamples(VK_SAMPLE_COUNT_1_BIT)
          .withExtent(
              VkExtent2D(3 * extent.width / fdmProperties.minFragmentDensityTexelSize.width / 2,
                         3 * extent.height / fdmProperties.minFragmentDensityTexelSize.height / 2))
          .withLayerCount(presentResources.numLayers)
          .withUsage(VK_IMAGE_USAGE_FRAGMENT_DENSITY_MAP_BIT_EXT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)
          .withFlags(VK_IMAGE_CREATE_FRAGMENT_DENSITY_MAP_OFFSET_BIT_QCOM)
          .buildImageWithMetadata(*_logicalDevice);
  _fdmOffsetProgram.texelSize = fdmProperties.minFragmentDensityTexelSize;

  {
    auto [stagingBuffer, stagingBufferMetadata] =
        BufferBuilder()
            .withSize(fdmImageMetadata.imageExtent.width * fdmImageMetadata.imageExtent.height * 2)
            .withUsage(VK_BUFFER_USAGE_TRANSFER_SRC_BIT)
            .buildStagingBufferWithMetadata(*_logicalDevice);
    const lib::Buffer<VkBufferImageCopy> copyRegions = fillImageWithCsfDistribution(
        fdmImageMetadata.imageExtent.width, fdmImageMetadata.imageExtent.height,
        presentResources.numLayers, stagingBuffer, stagingBufferMetadata);
    SingleTimeCommandBuffer handle(*_singleTimeCommandPool);
    handle.transitionImageLayout(
        fdmImage.getVkImage(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, 1, 0, presentResources.numLayers);
    handle.copyBufferToImage(stagingBuffer.getVkBuffer(), fdmImage.getVkImage(), copyRegions);
    handle.transitionImageLayout(
        fdmImage.getVkImage(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VK_IMAGE_LAYOUT_FRAGMENT_DENSITY_MAP_OPTIMAL_EXT, 0, 1, 0, presentResources.numLayers);
  }
  VkImageView imageView =
      ImageViewBuilder()
          .withSubresourceRange(VK_IMAGE_ASPECT_COLOR_BIT, 0, fdmImageMetadata.mipLevels, 0,
                                fdmImageMetadata.arrayLayers)
          .buildImageView(fdmImage, fdmImageMetadata);
  attachmentViews.push_back(imageView);
  _fdmOffsetProgram.fdmRef = _imageManager.storeImage(std::move(fdmImage), fdmImageMetadata);
  attachmentRefs = lib::Buffer<Ref<Image>>{
    std::move(collorAttachmentHandle), std::move(depthAttachmentHandle), _fdmOffsetProgram.fdmRef};
  _fdmOffsetProgram.granularity =
      _physicalDevice->getFragmentDensityMapOffsetProperties().fragmentDensityOffsetGranularity;

  RenderpassBuilder renderpassBuilder(_fdmOffsetProgram.attachmentLayout);
  if (_communicationLayer.isMultiviewEnabled()) {
    auto mask = lib::setNLeastSignificantBits<uint32_t>(presentResources.numLayers);
    renderpassBuilder.withMultiView({mask}, {mask});
  }

  RenderpassBuilder::Subpass& subpass =
      renderpassBuilder.createSubpass()
          .addOutputAttachment(0)
          .addOutputAttachment(1)
          .addOutputAttachment(2);

  _fdmOffsetProgram.renderPass = renderpassBuilder.build(*_logicalDevice);
  auto [offscreenFramebuffer, ofscreenFramebufferMetadata] =
      FramebufferBuilder()
          .withAttachments(attachmentViews)
          .withExtent(extent)
          .buildFramebufferWithMetadata(_fdmOffsetProgram.renderPass);
  _fdmOffsetProgram.offscreenFramebuffer = _framebufferManager.storeFramebuffer(
      std::move(offscreenFramebuffer), ofscreenFramebufferMetadata, attachmentRefs);

  auto imageViews = std::span(reinterpret_cast<const VkImageView*>(presentResources.imageViews),
                              presentResources.imageViewsCount);
  _fdmOffsetProgram.passthroughLayout.addPassthroughPresentAttachment(swapchainImageFormat);
  RenderpassBuilder passthroughRenderpassBuilder(_fdmOffsetProgram.passthroughLayout);
  if (_communicationLayer.isMultiviewEnabled()) {
    auto mask = lib::setNLeastSignificantBits<uint32_t>(presentResources.numLayers);
    passthroughRenderpassBuilder.withMultiView({mask}, {mask});
  }
  passthroughRenderpassBuilder
      .addDependency(VK_SUBPASS_EXTERNAL, 0, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
                     VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
                     VK_ACCESS_SHADER_READ_BIT)
      .createSubpass()
      .addOutputAttachment(0);
  _fdmOffsetProgram.passthroughRenderpass = passthroughRenderpassBuilder.build(*_logicalDevice);

  for (VkImageView imageView : imageViews) {
    auto [framebuffer, framebufferMetadata] =
        FramebufferBuilder()
            .addAttachment(imageView)
            .withExtent(extent)
            .buildFramebufferWithMetadata(_fdmOffsetProgram.passthroughRenderpass);
    _fdmOffsetProgram.framebuffers.push_back(_framebufferManager.storeFramebuffer(
        std::move(framebuffer), framebufferMetadata, {}, imageView));
  }

  _fdmOffsetProgram.graphicsPipelineHandle = _pipelineManager->createPBRProgram(
      _fdmOffsetProgram.renderPass, _fdmOffsetProgram.attachmentLayout,
      _communicationLayer.isMultiviewEnabled());
  _fdmOffsetProgram.passthroughPipeline =
      _pipelineManager->getPipeline(_pipelineManager->createPassthroughProgram(
          _fdmOffsetProgram.passthroughRenderpass, _fdmOffsetProgram.passthroughLayout));
  _fdmOffsetProgram.skyboxPipeline =
      _pipelineManager->getPipeline(_pipelineManager->createSkyboxProgram(
          _fdmOffsetProgram.renderPass, _fdmOffsetProgram.attachmentLayout));
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS createPresentingResourcesForFsr(
    const presentation::PresentResources& presentResources) {
  static constexpr VkSampleCountFlagBits msaaSamples = VK_SAMPLE_COUNT_2_BIT;
  const VkFormat swapchainImageFormat = static_cast<VkFormat>(presentResources.imageFormat);
  const VkExtent2D extent = VkExtent2D{presentResources.width, presentResources.height};
  _fsrProgram.attachmentLayout = AttachmentLayout(msaaSamples);
  _fsrProgram.attachmentLayout
      .addColorResolvePresentAttachment(swapchainImageFormat, VK_ATTACHMENT_LOAD_OP_DONT_CARE)
      .addColorAttachment(
          swapchainImageFormat, VK_ATTACHMENT_LOAD_OP_DONT_CARE, VK_ATTACHMENT_STORE_OP_DONT_CARE)
      .addDepthAttachment(VK_FORMAT_D24_UNORM_S8_UINT, VK_ATTACHMENT_STORE_OP_DONT_CARE)
      .addFragmentShadingRateAttachment();

  lib::Buffer<Ref<Image>> attachmentRefs;
  std::vector<VkImageView> attachmentViews;

  auto [colorAttachment, colorAttachmentMetadata] = createAttachment(
      *_logicalDevice, swapchainImageFormat, msaaSamples, extent, presentResources.numLayers,
      VK_IMAGE_ASPECT_COLOR_BIT,
      VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT);
  attachmentViews.push_back(colorAttachment.getVkImageView());
  Ref<Image> collorAttachmentHandle =
      _imageManager.storeImage(std::move(colorAttachment), colorAttachmentMetadata);

  auto [depthAtachment, depthAtachmentMetadata] = createAttachment(
      *_logicalDevice, VK_FORMAT_D24_UNORM_S8_UINT, msaaSamples, extent, presentResources.numLayers,
      VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT,
      VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT);
  attachmentViews.push_back(depthAtachment.getVkImageView());
  Ref<Image> depthAttachmentHandle =
      _imageManager.storeImage(std::move(depthAtachment), depthAtachmentMetadata);

  const VkPhysicalDeviceFragmentShadingRatePropertiesKHR fsrProperties =
      _physicalDevice->getFragmentShadingRateProperties();
  auto [fsrImage, fsrImageMetadata] =
      ImageBuilder()
          .withFormat(VK_FORMAT_R8_UINT)
          .withNumSamples(VK_SAMPLE_COUNT_1_BIT)
          .withExtent(VkExtent2D{
            (extent.width + fsrProperties.maxFragmentShadingRateAttachmentTexelSize.width - 1)
                / fsrProperties.maxFragmentShadingRateAttachmentTexelSize.width,
            (extent.height + fsrProperties.maxFragmentShadingRateAttachmentTexelSize.height - 1)
                / fsrProperties.maxFragmentShadingRateAttachmentTexelSize.height})
          .withLayerCount(presentResources.numLayers)
          .withUsage(
              VK_IMAGE_USAGE_FRAGMENT_SHADING_RATE_ATTACHMENT_BIT_KHR | VK_IMAGE_USAGE_STORAGE_BIT)
          .buildImageWithMetadata(*_logicalDevice);
  {
    SingleTimeCommandBuffer handle(*_singleTimeCommandPool);
    handle.transitionImageLayout(
        fsrImage.getVkImage(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_GENERAL, 0, 1, 0, fsrImageMetadata.arrayLayers);
  }

  VkImageView imageView =
      ImageViewBuilder()
          .withSubresourceRange(VK_IMAGE_ASPECT_COLOR_BIT, 0, fsrImageMetadata.mipLevels, 0,
                                fsrImageMetadata.arrayLayers)
          .buildImageView(fsrImage, fsrImageMetadata);
  attachmentViews.push_back(imageView);
  _computeDescriptorSetWriter.storeImageStorage(imageView, VK_IMAGE_LAYOUT_GENERAL);
  _computeDescriptorSetWriter.writeDescriptorSet(
      _logicalDevice->getVkDevice(), _computeDescriptorSet.getVkDescriptorSet());
  _fsrProgram.fsrRef = _imageManager.storeImage(std::move(fsrImage), fsrImageMetadata);
  attachmentRefs = lib::Buffer<Ref<Image>>{
    std::move(collorAttachmentHandle), std::move(depthAttachmentHandle), _fsrProgram.fsrRef};

  RenderpassBuilder renderpassBuilder(_fsrProgram.attachmentLayout);
  if (_communicationLayer.isMultiviewEnabled()) {
    auto mask = lib::setNLeastSignificantBits<uint32_t>(presentResources.numLayers);
    renderpassBuilder.withMultiView({mask}, {mask});
  }

  RenderpassBuilder::Subpass& subpass =
      renderpassBuilder.createSubpass()
          .addOutputAttachment(0)
          .addOutputAttachment(1)
          .addOutputAttachment(2)
          .withShadingRateAttachment(
              fsrProperties.maxFragmentShadingRateAttachmentTexelSize.width,
              fsrProperties.maxFragmentShadingRateAttachmentTexelSize.height);

  _fsrProgram.renderPass =
      renderpassBuilder
          .addDependency(
              VK_SUBPASS_EXTERNAL, 0,
              VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
                  | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
              VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
              VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
                  | VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
              VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT)
          .build(*_logicalDevice);

  auto imageViews = std::span(reinterpret_cast<const VkImageView*>(presentResources.imageViews),
                              presentResources.imageViewsCount);
  for (VkImageView imageView : imageViews) {
    auto [framebuffer, framebufferMetadata] =
        FramebufferBuilder()
            .addAttachment(imageView)
            .addAttachments(attachmentViews)
            .withExtent(extent)
            .buildFramebufferWithMetadata(_fsrProgram.renderPass);
    _fsrProgram.framebuffers.push_back(_framebufferManager.storeFramebuffer(
        std::move(framebuffer), framebufferMetadata, attachmentRefs, imageView));
  }

  _fsrProgram.fsrMapFillPipeline = _pipelineManager->getPipeline(
      _pipelineManager->createFragmentShadingRateProgram(*_logicalDevice));

  _fsrProgram.graphicsPipelineHandle = _pipelineManager->createPBRProgram(
      _fsrProgram.renderPass, _fsrProgram.attachmentLayout,
      _communicationLayer.isMultiviewEnabled());
  _fsrProgram.skyboxPipeline = _pipelineManager->getPipeline(
      _pipelineManager->createSkyboxProgram(_fsrProgram.renderPass, _fsrProgram.attachmentLayout));
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS createPresentingResources(
    const presentation::PresentResources& presentResources) {
  if (_extendedFeatures.fragmentShadingRateModifier.getSelectedFeature()
      == AttachmentBasedFragmentShadingRateModifier::SupportedFeature::
          FRAGMENT_DENSITY_MAP_OFFSET) {
    createPresentingResourcesForFdmOffset(presentResources);
  } else {
    createPresentingResourcesForFsr(presentResources);
  }
}

GCONTEXT_TEMPLATE
void GCONTEXT_CLASS waitDeviceIdle() const {
  vkDeviceWaitIdle(_logicalDevice->getVkDevice());
}

namespace {

std::tuple<Image, ImageMetadata> createSkybox(
    const LogicalDevice& logicalDevice, const CommandBuffer& commandBuffer,
    const AssetManager::ImageData& imageData, VkFormat format) {
  graphics::waitForAssetToLoad(imageData.loadState);
  auto [image, imageMetadata] =
      ImageBuilder()
          .withExtent(imageData.width, imageData.height)
          .withFormat(format)
          .withMipLevels(imageData.mipLevels)
          .withUsage(VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT)
          .withLayerCount(6)
          .withFlags(VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT)
          .buildImageWithMetadata(logicalDevice);
  commandBuffer.transitionImageLayout(
      image.getVkImage(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
      VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, imageMetadata.mipLevels, 0,
      imageMetadata.arrayLayers);
  Ref<Buffer> rfBuf(imageData.stagingBuffer);
  Ref<VirtualAllocation> rfVirt(imageData.virtualAllocation);
  commandBuffer.copyBufferToImage(rfBuf.getVkResource(), image.getVkImage(),
                                  internal::translateImageSubresourcesToVkBufferImageCopy(
                                      imageData.copyRegions, rfVirt.getMetadata().offset));
  commandBuffer.transitionImageLayout(
      image.getVkImage(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
      VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0, imageMetadata.mipLevels, 0,
      imageMetadata.arrayLayers);
  ImageViewBuilder()
      .withSubresourceRange(VK_IMAGE_ASPECT_COLOR_BIT, 0, imageMetadata.mipLevels, 0, 6)
      .buildImageView(image, imageMetadata);
  return std::make_tuple(std::move(image), imageMetadata);
}

std::tuple<Image, ImageMetadata> createCubemap(
    const LogicalDevice& logicalDevice, const CommandBuffer& commandBuffer,
    VkImageAspectFlags aspect, VkFormat format, VkImageUsageFlags additionalUsage) {
  auto [image, imageMetadata] =
      ImageBuilder()
          .withExtent(1024 * 4, 1024 * 4)
          .withFormat(format)
          .withUsage(VK_IMAGE_USAGE_SAMPLED_BIT | additionalUsage)
          .withLayerCount(6)
          .withFlags(VK_IMAGE_CREATE_CUBE_COMPATIBLE_BIT)
          .buildImageWithMetadata(logicalDevice);
  commandBuffer.transitionImageLayout(
      image.getVkImage(), aspect, VK_IMAGE_LAYOUT_UNDEFINED,
      VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0, imageMetadata.mipLevels, 0,
      imageMetadata.arrayLayers);
  ImageViewBuilder().withSubresourceRange(aspect, 0, 1, 0, 6).buildImageView(image, imageMetadata);
  return std::make_tuple(std::move(image), imageMetadata);
}

std::tuple<Image, ImageMetadata> createShadowmap(
    const LogicalDevice& logicalDevice, const CommandBuffer& commandBuffer, uint32_t width,
    uint32_t height, VkFormat format) {
  auto [image, imageMetadata] =
      ImageBuilder()
          .withExtent(width, height)
          .withFormat(format)
          .withUsage(VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT)
          .buildImageWithMetadata(logicalDevice);
  commandBuffer.transitionImageLayout(
      image.getVkImage(), VK_IMAGE_ASPECT_DEPTH_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
      VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, 0, imageMetadata.mipLevels, 0,
      imageMetadata.arrayLayers);
  ImageViewBuilder()
      .withSubresourceRange(VK_IMAGE_ASPECT_DEPTH_BIT, 0, 1, 0, 1)
      .buildImageView(image, imageMetadata);
  return std::make_tuple(std::move(image), imageMetadata);
}

std::tuple<Image, ImageMetadata> createTexture2D(
    const LogicalDevice& logicalDevice, const CommandBuffer& commandBuffer,
    const AssetManager::ImageData& imageData, VkFormat format, float samplerAnisotropy) {
  auto [image, imageMetadata] =
      ImageBuilder()
          .withExtent(imageData.width, imageData.height)
          .withFormat(format)
          .withMipLevels(imageData.mipLevels == 1 ?
                             static_cast<uint32_t>(
                                 std::floor(std::log2(std::max(imageData.width, imageData.height))))
                                 + 1 :
                             imageData.mipLevels)
          .withUsage(VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT
                     | VK_IMAGE_USAGE_SAMPLED_BIT)
          .buildImageWithMetadata(logicalDevice);
  commandBuffer.transitionImageLayout(
      image.getVkImage(), VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
      VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 0, imageMetadata.mipLevels, 0,
      imageMetadata.arrayLayers);
  Ref<Buffer> rfBuf(imageData.stagingBuffer);
  Ref<VirtualAllocation> rfVirt(imageData.virtualAllocation);
  commandBuffer.copyBufferToImage(rfBuf.getVkResource(), image.getVkImage(),
                                  internal::translateImageSubresourcesToVkBufferImageCopy(
                                      imageData.copyRegions, rfVirt.getMetadata().offset));
  commandBuffer.generateMipmaps(
      image.getVkImage(), imageMetadata.imageFormat, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
      imageMetadata.imageExtent.width, imageMetadata.imageExtent.height, imageMetadata.mipLevels,
      imageMetadata.arrayLayers);
  ImageViewBuilder()
      .withSubresourceRange(VK_IMAGE_ASPECT_COLOR_BIT, 0, imageMetadata.mipLevels, 0, 1)
      .buildImageView(image, imageMetadata);
  return std::make_tuple(std::move(image), imageMetadata);
}

std::tuple<Image, ImageMetadata> createAttachment(
    const LogicalDevice& logicalDevice, VkFormat format, VkSampleCountFlagBits samples,
    VkExtent2D extent, uint32_t numLayers, VkImageAspectFlags aspect, VkImageUsageFlags usage,
    VkImageCreateFlags flags) {
  auto [image, imageMetadata] =
      ImageBuilder()
          .withFormat(format)
          .withNumSamples(samples)
          .withExtent(extent)
          .withLayerCount(numLayers)
          .withUsage(usage)
          .withFlags(flags)
          .buildImageWithMetadata(logicalDevice);
  ImageViewBuilder()
      .withSubresourceRange(aspect, 0, 1, 0, numLayers)
      .buildImageView(image, imageMetadata);
  return std::make_tuple(std::move(image), imageMetadata);
}

}  // namespace

// Explicit instantiation of the specializations that are actually used.
// These must appear AFTER all member definitions above.
template class GraphicsContext<false>;

template class GraphicsContext<true>;

}  // namespace graphics::vulkan

#undef GCONTEXT_CLASS
#undef GCONTEXT_TEMPLATE
