#pragma once

#include <memory>
#include <tuple>

#include "common/abstractions/graphics_context.h"
#include "graphics/vulkan/graphics_context/presentation_plugin.h"
#include "graphics/vulkan/wrapper/debug_messenger/debug_messenger.h"
#include "graphics/vulkan/wrapper/instance/instance.h"
#include "graphics/vulkan/wrapper/logical_device/logical_device.h"
#include "graphics/vulkan/wrapper/physical_device/optional_extended_features.h"
#include "graphics/vulkan/wrapper/physical_device/physical_device.h"
#include "graphics/vulkan/wrapper/surface/surface.h"
#include "platform/system.h"
#include "platform/window/window.h"
#include "presentation/graphics_plugin.h"
#include "presentation_graphics_communication/presentation_graphics_communication.h"

namespace graphics::vulkan {

class GraphicsPlugin : public presentation::GraphicsPlugin {
  GraphicsPlugin(std::shared_ptr<Instance> instance, std::shared_ptr<DebugMessenger> debugMessenger,
                 Surface&& surface, std::shared_ptr<PhysicalDevice> physicalDevice,
                 PhysicalDeviceOptionalExtendedFeatures optionalExtendedFeatures,
                 std::shared_ptr<LogicalDevice> logicalDevice,
                 std::shared_ptr<PresentationPlugin> presentationPlugin) noexcept;

public:
  ~GraphicsPlugin() override = default;

  static std::tuple<std::unique_ptr<GraphicsPlugin>, std::shared_ptr<PresentationPlugin>> create(
      const platform::Window& window);

  std::unique_ptr<common::GraphicsContext> createGraphicsContext(
      const platform::System& system,
      engine::PresentationGraphicsCommunication& cummunicationLayer) override;

private:
  std::shared_ptr<Instance> _instance;
  std::shared_ptr<DebugMessenger> _debugMessenger;
  Surface _surface;
  std::shared_ptr<PhysicalDevice> _physicalDevice;
  PhysicalDeviceOptionalExtendedFeatures _optionalExtendedFeatures;
  std::shared_ptr<LogicalDevice> _logicalDevice;
  std::shared_ptr<PresentationPlugin> _presentationPlugin;
};

}  // namespace graphics::vulkan
