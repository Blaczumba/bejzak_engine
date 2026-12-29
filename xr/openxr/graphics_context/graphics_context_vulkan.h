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
#include "graphics/rendering_context.h"
#include "graphics/vulkan/wrapper/debug_messenger/debug_messenger.h"
#include "graphics/vulkan/wrapper/instance/instance.h"
#include "graphics/vulkan/wrapper/logical_device/logical_device.h"
#include "graphics/vulkan/wrapper/physical_device/optional_extended_features.h"
#include "graphics/vulkan/wrapper/physical_device/physical_device.h"
#include "graphics_context.h"
#include "lib/buffer/buffer.h"
#include "lib/types/noncopyable.h"
#include "platform/system.h"
#include "presentation/present_resources.h"
#include "presentation_graphics_communication/presentation_graphics_communication.h"

namespace xr::openxr {

// Owns the basic Vulkan objects. They point to each other, so the context is neither copyable nor
// movable. It must outlive every object created from it.
class GraphicsContextVulkan final : public GraphicsContext, private lib::Noncopyable {
public:
  GraphicsContextVulkan(XrInstance xrInstance, XrSystemId xrSystemId);

  ~GraphicsContextVulkan() override;

  const XrBaseInStructure& getBinding() const override;

  std::optional<int64_t> selectFirstSupportedSwapchainFormat(
      XrSession session, std::initializer_list<graphics::Format> formats) const override;

  std::optional<int64_t> isSupportedSwapchainFormat(
      XrSession session, graphics::Format format) const override;

  void createSwapchainContext(XrSwapchain swapchain, int64_t format, uint32_t width,
                              uint32_t height, uint32_t layerCount) override;

  presentation::PresentResources getSwapchainContext(XrSwapchain swapchain) override;

  std::unique_ptr<graphics::RenderingContext> createRenderingContext(
      const platform::System& system,
      engine::PresentationGraphicsCommunication& cummunicationLayer) override;

private:
  // The order of the members matters: each object depends on the ones declared before it.
  graphics::vulkan::Instance _instance;
  graphics::vulkan::DebugMessenger _debugMessenger;
  graphics::vulkan::PhysicalDevice _physicalDevice;
  graphics::vulkan::PhysicalDeviceOptionalExtendedFeatures _extendedFeatures;
  graphics::vulkan::LogicalDevice _logicalDevice;

  XrGraphicsBindingVulkanKHR _graphicsBinding;

  std::unordered_map<XrSwapchain, presentation::PresentResources> _presentResources;
  std::unordered_map<XrSwapchain, lib::Buffer<VkImageView>> _swapchainViews;
};

}  // namespace xr::openxr
