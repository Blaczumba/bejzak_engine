#pragma once

#include <memory>

#include "graphics/rendering_context.h"
#include "graphics/vulkan/graphics_context/presentation_plugin.h"
#include "graphics/vulkan/wrapper/debug_messenger/debug_messenger.h"
#include "graphics/vulkan/wrapper/instance/instance.h"
#include "graphics/vulkan/wrapper/logical_device/logical_device.h"
#include "graphics/vulkan/wrapper/physical_device/optional_extended_features.h"
#include "graphics/vulkan/wrapper/physical_device/physical_device.h"
#include "graphics/vulkan/wrapper/surface/surface.h"
#include "lib/types/noncopyable.h"
#include "platform/system.h"
#include "platform/window/window.h"
#include "presentation_graphics_communication/presentation_graphics_communication.h"

namespace graphics::vulkan {

// Owns the basic Vulkan objects. They point to each other, so the context is neither copyable nor
// movable. It must outlive every object created from it.
class GraphicsContext : private lib::Noncopyable {
public:
  explicit GraphicsContext(const platform::Window& window);

  PresentationPlugin createPresentationPlugin(const platform::Window& window) const;

  // The returned context refers to presentationPlugin, which must outlive it.
  std::unique_ptr<graphics::RenderingContext> createRenderingContext(
      const platform::System& system, engine::PresentationGraphicsCommunication& communicationLayer,
      PresentationPlugin& presentationPlugin) const;

private:
  // The order of the members matters: each object depends on the ones declared before it.
  Instance _instance;
  DebugMessenger _debugMessenger;
  Surface _surface;
  PhysicalDevice _physicalDevice;
  PhysicalDeviceOptionalExtendedFeatures _optionalExtendedFeatures;
  LogicalDevice _logicalDevice;
};

}  // namespace graphics::vulkan
