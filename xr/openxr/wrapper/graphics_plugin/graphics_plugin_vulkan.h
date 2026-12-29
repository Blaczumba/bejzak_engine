#pragma once

#if ANDROID
  #include <jni.h>
#endif
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <openxr/openxr.h>
#include <vulkan/vulkan.h>  // Vulkan needs to be included before openxr_platform.h
#include <openxr/openxr_platform.h>
#include <optional>
#include <unordered_map>

#include "graphics/format.h"
#include "graphics/graphics_context.h"
#include "graphics/vulkan/wrapper/debug_messenger/debug_messenger.h"
#include "graphics/vulkan/wrapper/instance/instance.h"
#include "graphics/vulkan/wrapper/logical_device/logical_device.h"
#include "graphics/vulkan/wrapper/physical_device/optional_extended_features.h"
#include "graphics/vulkan/wrapper/physical_device/physical_device.h"
#include "graphics_plugin.h"
#include "lib/buffer/buffer.h"
#include "platform/system.h"
#include "presentation/present_resources.h"
#include "presentation_graphics_communication/presentation_graphics_communication.h"

namespace xr::openxr {

class GraphicsPluginVulkan final : public GraphicsPlugin {
  GraphicsPluginVulkan(
      std::shared_ptr<graphics::vulkan::Instance> instance,
      std::shared_ptr<graphics::vulkan::DebugMessenger> debugMessenger,
      std::shared_ptr<graphics::vulkan::PhysicalDevice> physicalDevice,
      graphics::vulkan::PhysicalDeviceOptionalExtendedFeatures extendedFeatures,
      std::shared_ptr<graphics::vulkan::LogicalDevice> logicalDevice) noexcept;

public:
  static std::unique_ptr<GraphicsPluginVulkan> create(XrInstance xrInstance, XrSystemId xrSystemId);

  ~GraphicsPluginVulkan() override;

  const XrBaseInStructure& getBinding() const override;

  std::optional<int64_t> selectFirstSupportedSwapchainFormat(
      XrSession session, std::initializer_list<graphics::Format> formats) const override;

  std::optional<int64_t> isSupportedSwapchainFormat(
      XrSession session, graphics::Format format) const override;

  void createSwapchainContext(XrSwapchain swapchain, int64_t format, uint32_t width,
                              uint32_t height, uint32_t layerCount) override;

  presentation::PresentResources getSwapchainContext(XrSwapchain swapchain) override;

  std::unique_ptr<graphics::GraphicsContext> createGraphicsContext(
      const platform::System& system,
      engine::PresentationGraphicsCommunication& cummunicationLayer) override;

private:
  std::shared_ptr<graphics::vulkan::Instance> _instance;
  std::shared_ptr<graphics::vulkan::DebugMessenger> _debugMessenger;
  std::shared_ptr<graphics::vulkan::PhysicalDevice> _physicalDevice;
  graphics::vulkan::PhysicalDeviceOptionalExtendedFeatures _extendedFeatures;
  std::shared_ptr<graphics::vulkan::LogicalDevice> _logicalDevice;

  XrGraphicsBindingVulkanKHR _graphicsBinding;

  std::unordered_map<XrSwapchain, presentation::PresentResources> _presentResources;
  std::unordered_map<XrSwapchain, lib::Buffer<VkImageView>> _swapchainViews;
};

}  // namespace xr::openxr
