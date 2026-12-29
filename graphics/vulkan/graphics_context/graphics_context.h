#pragma once

#include <array>
#include <cstdint>
#include <glm/glm.hpp>
#include <iostream>
#include <memory>
#include <span>
#include <tuple>
#include <unordered_map>
#include <utility>
#include <vector>
#include <vulkan/vulkan.h>

#include "common/entity_component_system/entity/entity.h"
#include "common/entity_component_system/registry/registry.h"
#include "common/model_loader/model_loader.h"
#include "common/object/object.h"
#include "common/scene/octree.h"
#include "common/util/primitives.h"
#include "common/util/resource_handles.h"
#include "graphics/graphics_context.h"
#include "graphics/vulkan/graphics_context/presentation_plugin.h"
#include "graphics/vulkan/resource_manager/asset_manager.h"
#include "graphics/vulkan/resource_manager/bindless_descriptor_set_writer.h"
#include "graphics/vulkan/resource_manager/buffer_manager.h"
#include "graphics/vulkan/resource_manager/framebuffer_manager.h"
#include "graphics/vulkan/resource_manager/image_manager.h"
#include "graphics/vulkan/resource_manager/pipeline_manager.h"
#include "graphics/vulkan/resource_manager/ref.h"
#include "graphics/vulkan/resource_manager/sampler_manager.h"
#include "graphics/vulkan/wrapper/command_buffer/command_buffer.h"
#include "graphics/vulkan/wrapper/command_buffer/command_pool.h"
#include "graphics/vulkan/wrapper/debug_messenger/debug_messenger.h"
#include "graphics/vulkan/wrapper/descriptor_set/descriptor_pool.h"
#include "graphics/vulkan/wrapper/descriptor_set/descriptor_set.h"
#include "graphics/vulkan/wrapper/descriptor_set/descriptor_set_writer.h"
#include "graphics/vulkan/wrapper/framebuffer/framebuffer.h"
#include "graphics/vulkan/wrapper/instance/instance.h"
#include "graphics/vulkan/wrapper/logical_device/logical_device.h"
#include "graphics/vulkan/wrapper/memory_objects/buffer.h"
#include "graphics/vulkan/wrapper/memory_objects/image.h"
#include "graphics/vulkan/wrapper/physical_device/optional_extended_features.h"
#include "graphics/vulkan/wrapper/physical_device/physical_device.h"
#include "graphics/vulkan/wrapper/pipeline/pipeline.h"
#include "graphics/vulkan/wrapper/render_pass/attachment_layout.h"
#include "graphics/vulkan/wrapper/render_pass/render_pass.h"
#include "graphics/vulkan/wrapper/sampler/sampler.h"
#include "graphics/vulkan/wrapper/synchronization/fence.h"
#include "platform/file_loader/file_loader.h"
#include "presentation/present_resources.h"
#include "presentation_graphics_communication/presentation_graphics_communication.h"

namespace graphics::vulkan {

inline VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback1(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData, void* pUserData) {
  std::cerr << "[Vulkan Validation] " << "Severity: " << messageSeverity << ", "
            << "Type: " << messageType << std::endl
            << "Message: " << pCallbackData->pMessage << std::endl;

  return VK_FALSE;
}

template <bool SYNCED_OUTSIDE>
class GraphicsContext final : public graphics::GraphicsContext {
  GraphicsContext(
      std::shared_ptr<Instance> instance, std::shared_ptr<DebugMessenger> debugMessenger,
      std::shared_ptr<PhysicalDevice> physicalDevice, std::shared_ptr<LogicalDevice> logicalDevice,
      PhysicalDeviceOptionalExtendedFeatures extendedFeatures,
      const platform::FileLoader& fileLoader,
      engine::PresentationGraphicsCommunication& cummunicationLayer,
      std::shared_ptr<PresentationPlugin> presentationPlugin);

public:
  static std::unique_ptr<graphics::GraphicsContext> create(
      std::shared_ptr<Instance> instance, std::shared_ptr<DebugMessenger> debugMessenger,
      std::shared_ptr<PhysicalDevice> physicalDevice, std::shared_ptr<LogicalDevice> logicalDevice,
      PhysicalDeviceOptionalExtendedFeatures extendedFeatures,
      const platform::FileLoader& fileLoader,
      engine::PresentationGraphicsCommunication& cummunicationLayer,
      std::shared_ptr<PresentationPlugin> presentationPlugin = nullptr);

  ~GraphicsContext();

  void draw() override;

  void initializeResources() override;

  AssetManager* getAssetManager() override;

  void waitCompleteExecution() const override;

  void createPresentingResources(const presentation::PresentResources& presentResources) override;

  void waitDeviceIdle() const override;

  static constexpr uint32_t MAX_THREADS_IN_POOL = 2;

private:
  std::shared_ptr<Instance> _instance;
  std::shared_ptr<DebugMessenger> _debugMessenger;
  std::shared_ptr<PhysicalDevice> _physicalDevice;
  std::shared_ptr<LogicalDevice> _logicalDevice;
  PhysicalDeviceOptionalExtendedFeatures _extendedFeatures;
  std::shared_ptr<PresentationPlugin> _presentationPlugin;
  engine::PresentationGraphicsCommunication& _communicationLayer;

  const platform::FileLoader& _fileLoader;

  uint8_t _currentFrame = 0;

  std::array<Fence, MAX_FRAMES_IN_FLIGHT> _frameFences;

  std::shared_ptr<CommandPool> _singleTimeCommandPool;

  BufferManager _bufferManager;
  ImageManager _imageManager;
  FramebufferManager _framebufferManager;
  std::unique_ptr<AssetManager> _assetManager;
  std::unique_ptr<SamplerManager> _samplerManager;
  std::unique_ptr<PipelineManager> _pipelineManager;

  std::shared_ptr<DescriptorPool> _bindlessDescriptorPool;
  DescriptorSet _bindlessDescriptorSet;
  std::unique_ptr<BindlessDescriptorSetWriter> _bindlessWriter;

  std::shared_ptr<DescriptorPool> _descriptorPool;
  DescriptorSet _dynamicDescriptorSet;
  DescriptorSetWriter _dynamicDescriptorSetWriter;
  DescriptorSet _computeDescriptorSet;
  DescriptorSetWriter _computeDescriptorSetWriter;

  // Temporal objects for demonstration:
  std::array<std::shared_ptr<CommandPool>, MAX_THREADS_IN_POOL + 1> _commandPools;
  std::array<CommandBuffer, MAX_FRAMES_IN_FLIGHT> _primaryCommandBuffer;
  std::array<std::array<CommandBuffer, MAX_FRAMES_IN_FLIGHT>, MAX_THREADS_IN_POOL>
      _secondaryCommandBuffers;

  std::vector<Object> _objects;
  std::unique_ptr<Octree> _octree;
  Registry _registry;

  struct FdmOffsetProgram {
    Renderpass renderPass;
    AttachmentLayout attachmentLayout;
    Ref<Image> fdmRef;
    std::vector<Ref<Framebuffer>> framebuffers;

    Pipeline* passthroughPipeline;
    UniformTextureHandle passthroughImageHandle;
    Ref<Framebuffer> offscreenFramebuffer;
    Renderpass passthroughRenderpass;
    AttachmentLayout passthroughLayout;

    PipelineHandle graphicsPipelineHandle;
    Pipeline* skyboxPipeline;

    VkExtent2D granularity;
    VkExtent2D texelSize;
  } _fdmOffsetProgram;

  struct FsrProgram {
    Renderpass renderPass;
    AttachmentLayout attachmentLayout;
    Ref<Image> fsrRef;
    std::vector<Ref<Framebuffer>> framebuffers;

    Pipeline* fsrMapFillPipeline;

    PipelineHandle graphicsPipelineHandle;
    Pipeline* skyboxPipeline;
  } _fsrProgram;

  struct DefaultProgram {
    Renderpass renderPass;
    AttachmentLayout attachmentLayout;
    std::vector<Ref<Framebuffer>> framebuffers;
  } _defaultProgram;

  // Shadowmap
  Renderpass _shadowRenderPass;
  AttachmentLayout _shadowAttachmentLayout;
  Ref<Framebuffer> _shadowFramebuffer;
  Ref<Image> _shadowMapRef;
  Pipeline* _shadowPipeline;
  UniformTextureHandle _shadowHandle;

  // Skybox.
  Entity _skyboxEntity;

  // Raziel.
  Entity _razielEntity;

  // Mirror cubemap
  // First pass.
  Renderpass _envMappingRenderPass;
  AttachmentLayout _envMappingAttachmentLayout;
  Ref<Framebuffer> _envMappingFramebuffer;
  Pipeline* _envMappingPipeline;
  Buffer _envMappingUniformBuffer;
  UniformBufferHandle _envMappingHandle;
  std::array<Image, 2> _envMappingAttachments;
  UniformTextureHandle _envMappingTextureHandle;
  // Second pass.
  Pipeline* _phongEnvMappingPipeline;

  // PBR objects.
  std::vector<Object> objects;

  Pipeline* _graphicsTesselationPipeline;
  PipelineHandle _graphicsTesselationPipelineHandle;

  // Blinn Phong Tesselation.
  PipelineHandle _blinnPhongTesselationPipelineHandle;

  UniformBufferLight _ubLight;
  Ref<Buffer> _dynamicUniformBuffersCamera;
  Buffer _lightBuffer;
  UniformBufferHandle _lightHandle;

  void setup();

  Entity loadObject(VkCommandBuffer commandBuffer, const common::AssetData& cubeData,
                    PipelineHandle pipelineHandle, Image&& image, const ImageMetadata& metadata);

  void createDescriptorSets();

  void createEnvMappingResources();

  void createShadowResources();

  void createGraphicsPipelines();

  void createCommandBuffers();

  void createSyncObjects();

  std::tuple<UniformTextureHandle, ImageHandle> getOrLoadTexture(
      std::unordered_map<uint64_t, std::pair<UniformTextureHandle, ImageHandle>>& textureCache,
      const AssetManager::ImageData& textureID, VkFormat format, const CommandBuffer& commandBuffer,
      float maxSamplerAnisotropy, Ref<Sampler>& samplerRef);

  void loadObjects(std::span<const common::AssetData> sceneData, PipelineHandle pipelineHandle);

  void createOctreeScene();

  void recordShadowCommandBuffer(const CommandBuffer& commandBuffer);

  void recordEnvMappingCommandBuffer(const CommandBuffer& commandBuffer);

  void updateUniformBuffer(uint32_t currentFrame);

  void recordOctreeSecondaryCommandBuffer(
      const CommandBuffer& commandBuffer, const OctreeNode* rootNode,
      std::span<const glm::vec4> planes, std::span<VkDescriptorSet> descriptorSets,
      std::span<uint32_t> dynamicUniformBufferOffsets);

  void recordCommandBuffer(const glm::mat4& cameraProj, const glm::mat4& cameraView,
                           uint32_t imageIndex, std::pair<uint32_t, uint32_t> screenPos);

  void recordCommandBufferFdmOffset(
      const glm::mat4& cameraProj, const glm::mat4& cameraView, uint32_t imageIndex,
      std::span<const std::pair<uint32_t, uint32_t>> screenPoses);

  void createPresentingResourcesForFdmOffset(
      const presentation::PresentResources& presentResources);

  void createPresentingResourcesForFsr(const presentation::PresentResources& presentResources);
};

// The two specializations are explicitly instantiated in graphics_context.cpp.
// Declaring them extern here prevents other translation units from trying to
// implicitly instantiate the member definitions.
extern template class GraphicsContext<false>;

extern template class GraphicsContext<true>;

}  // namespace graphics::vulkan
