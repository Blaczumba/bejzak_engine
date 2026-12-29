#include "graphics/vulkan/graphics_context/graphics_context.h"

#include <memory>
#include <tuple>
#include <vector>
#include <vulkan/vulkan.h>

#include "graphics/rendering_context.h"
#include "graphics/vulkan/graphics_context/presentation_plugin.h"
#include "graphics/vulkan/graphics_context/rendering_context.h"
#include "graphics/vulkan/wrapper/debug_messenger/debug_messenger.h"
#include "graphics/vulkan/wrapper/instance/instance.h"
#include "graphics/vulkan/wrapper/instance/validation_layers.h"
#include "graphics/vulkan/wrapper/logical_device/logical_device.h"
#include "graphics/vulkan/wrapper/physical_device/extensions_connector.h"
#include "graphics/vulkan/wrapper/physical_device/modifiers.h"
#include "graphics/vulkan/wrapper/physical_device/optional_extended_features.h"
#include "graphics/vulkan/wrapper/physical_device/physical_device.h"
#include "graphics/vulkan/wrapper/surface/surface.h"
#include "platform/system.h"
#include "platform/window/window.h"
#include "presentation_graphics_communication/presentation_graphics_communication.h"

namespace graphics::vulkan {
namespace {

Instance createInstance(const platform::Window& window) {
  std::vector<const char*> requiredExtensions;
  requiredExtensions.append_range(window.getVulkanExtensions());
#ifdef VALIDATION_LAYERS_ENABLED
  requiredExtensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
#endif  // VALIDATION_LAYERS_ENABLED
  requiredExtensions.push_back(VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME);
  return Instance::create("Bejzak Engine", requiredExtensions, debugCallback1);
}

DebugMessenger createDebugMessenger(const Instance& instance) {
#ifdef VALIDATION_LAYERS_ENABLED
  return DebugMessenger::create(instance, debugCallback1);
#else
  return DebugMessenger();
#endif  // VALIDATION_LAYERS_ENABLED
}

LogicalDevice createLogicalDevice(const PhysicalDevice& physicalDevice,
                                  PhysicalDeviceOptionalExtendedFeatures* extendedFeatures) {
  ExtensionsConnector extensionsConnector(physicalDevice);
  extensionsConnector.withDescriptorIndexingExtension()
      .withBufferDeviceAddressExtension()
      .withIndexTypeUint8Extension()
      .withInheritedViewportScissorExtension()  // This should be the optional extension.
      .withMultiviewExtension()
      .withStorage8BitExtension()
      .withStorage16BitExtension()
      .withSynchronization2();
  std::tie(extendedFeatures->fragmentShadingRateModifier, std::ignore) =
      AttachmentBasedFragmentShadingRateModifier::create(
          physicalDevice, extensionsConnector,
          AttachmentBasedFragmentShadingRateModifier::SupportedFeature::FRAGMENT_SHADING_RATE);

  return LogicalDeviceBuilder()
      .withPhysicalDeviceFeatures2(extensionsConnector.getVkPhysicalDeviceFeatures2())
      .withExtensions(extensionsConnector.getAvailableRequestedDeviceExtensions())
#ifdef VALIDATION_LAYERS_ENABLED
      .withValidationLayers(validationLayers)
#endif  // VALIDATION_LAYERS_ENABLED
      .build(physicalDevice);
}

}  // namespace

GraphicsContext::GraphicsContext(const platform::Window& window)
  : _instance(createInstance(window)), _debugMessenger(createDebugMessenger(_instance)),
    _surface(Surface::create(_instance, window)),
    _physicalDevice(PhysicalDevice::create(_instance, _surface.getVkSurface())),
    _logicalDevice(createLogicalDevice(_physicalDevice, &_optionalExtendedFeatures)) {}

PresentationPlugin GraphicsContext::createPresentationPlugin(const platform::Window& window) const {
  const auto [width, height] = window.getFramebufferSize();
  return PresentationPlugin::create(_logicalDevice, _surface.getVkSurface(), width, height);
}

std::unique_ptr<graphics::RenderingContext> GraphicsContext::createRenderingContext(
    const platform::System& system, engine::PresentationGraphicsCommunication& communicationLayer,
    PresentationPlugin& presentationPlugin) const {
  auto renderingContext = RenderingContext<false>::create(
      _logicalDevice, _optionalExtendedFeatures, system.getFileLoader(), communicationLayer,
      &presentationPlugin);
  renderingContext->createPresentingResources(presentationPlugin.getPresentResources());
  renderingContext->initializeResources();
  return renderingContext;
}

}  // namespace graphics::vulkan
