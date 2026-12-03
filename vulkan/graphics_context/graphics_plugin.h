#pragma once

#include <memory>
#include <vulkan/vulkan.h>

#include "common/abstractions/graphics_context.h"
#include "common/window/window.h"
#include "presentation/graphics_plugin.h"
#include "vulkan/graphics_context/presentation_plugin.h"
#include "vulkan/wrapper/debug_messenger/debug_messenger.h"
#include "vulkan/wrapper/logical_device/logical_device.h"
#include "vulkan/wrapper/physical_device/optional_extended_features.h"
#include "vulkan/wrapper/physical_device/physical_device.h"
#include "vulkan/wrapper/surface/surface.h"

namespace vlkn {

class GraphicsPlugin : public presentation::GraphicsPlugin {
  GraphicsPlugin(std::shared_ptr<Window> window, std::shared_ptr<Instance> instance,
                 std::shared_ptr<DebugMessenger> debugMessenger, Surface&& surface,
                 std::shared_ptr<PhysicalDevice> physicalDevice,
                 PhysicalDeviceOptionalExtendedFeatures optionalExtendedFeatures,
                 std::shared_ptr<LogicalDevice> logicalDevice,
                 std::shared_ptr<PresentationPlugin> presentationPlugin) noexcept;

public:
  static std::unique_ptr<GraphicsPlugin> create(std::shared_ptr<Window> window);

  ~GraphicsPlugin() = default;

  common::PresentationPlugin& getPresentationPlugin() override;

  std::unique_ptr<common::GraphicsContext> createGraphicsContext(
      const engine::System& system,
      std::shared_ptr<engine::PresentationGraphicsCommunication> cummunication) override;

private:
  std::shared_ptr<Window> _window;

  std::shared_ptr<Instance> _instance;
  std::shared_ptr<DebugMessenger> _debugMessenger;
  Surface _surface;
  std::shared_ptr<PhysicalDevice> _physicalDevice;
  PhysicalDeviceOptionalExtendedFeatures _optionalExtendedFeatures;
  std::shared_ptr<LogicalDevice> _logicalDevice;
  std::shared_ptr<PresentationPlugin> _presentationPlugin;
};

}  // namespace vlkn
