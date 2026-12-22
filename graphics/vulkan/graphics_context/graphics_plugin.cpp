#include "graphics/vulkan/graphics_context/graphics_plugin.h"

#include <memory>
#include <tuple>
#include <utility>
#include <vector>
#include <vulkan/vulkan.h>

#include "common/abstractions/graphics_context.h"
#include "graphics/vulkan/graphics_context/graphics_context.h"
#include "graphics/vulkan/graphics_context/presentation_plugin.h"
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

GraphicsPlugin::GraphicsPlugin(
    std::shared_ptr<Instance> instance, std::shared_ptr<DebugMessenger> debugMessenger,
    Surface&& surface, std::shared_ptr<PhysicalDevice> physicalDevice,
    PhysicalDeviceOptionalExtendedFeatures optionalExtendedFeatures,
    std::shared_ptr<LogicalDevice> logicalDevice,
    std::shared_ptr<PresentationPlugin> presentationPlugin) noexcept
  : _instance(instance), _debugMessenger(debugMessenger), _surface(std::move(surface)),
    _physicalDevice(physicalDevice), _optionalExtendedFeatures(optionalExtendedFeatures),
    _logicalDevice(logicalDevice), _presentationPlugin(std::move(presentationPlugin)) {}

std::tuple<std::unique_ptr<GraphicsPlugin>, std::shared_ptr<PresentationPlugin>>
GraphicsPlugin::create(const platform::Window& window) {
  std::vector<const char*> requiredExtensions;
  requiredExtensions.append_range(window.getVulkanExtensions());
#ifdef VALIDATION_LAYERS_ENABLED
  requiredExtensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
#endif  // VALIDATION_LAYERS_ENABLED
  requiredExtensions.push_back(VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME);
  std::shared_ptr<Instance> instance =
      Instance::createPtr("Bejzak Engine", requiredExtensions, debugCallback1);
  std::shared_ptr<DebugMessenger> debugMessenger;
#ifdef VALIDATION_LAYERS_ENABLED
  debugMessenger = DebugMessenger::createPtr(*instance, debugCallback1);
#endif
  Surface surface = Surface::create(*instance, window);
  std::shared_ptr<PhysicalDevice> physicalDevice =
      PhysicalDevice::create(*instance, surface.getVkSurface());

  std::unique_ptr<ExtensionsConnector> extensionsConnector =
      std::make_unique<ExtensionsConnector>(*physicalDevice);
  extensionsConnector->withDescriptorIndexingExtension()
      .withBufferDeviceAddressExtension()
      .withIndexTypeUint8Extension()
      .withInheritedViewportScissorExtension()  // This should be the optional extension.
      .withMultiviewExtension()
      .withStorage8BitExtension()
      .withStorage16BitExtension()
      .withSynchronization2();
  PhysicalDeviceOptionalExtendedFeatures extendedFeatures;
  const char* fragmentShadingRateAttachmentExtension;
  std::tie(extendedFeatures.fragmentShadingRateModifier, fragmentShadingRateAttachmentExtension) =
      AttachmentBasedFragmentShadingRateModifier::create(
          *physicalDevice, *extensionsConnector,
          AttachmentBasedFragmentShadingRateModifier::SupportedFeature::FRAGMENT_SHADING_RATE);

  std::shared_ptr<LogicalDevice> logicalDevice =
      LogicalDeviceBuilder()
          .withPhysicalDeviceFeatures2(extensionsConnector->getVkPhysicalDeviceFeatures2())
          .withExtensions(extensionsConnector->getAvailableRequestedDeviceExtensions())
#ifdef VALIDATION_LAYERS_ENABLED
          .withValidationLayers(validationLayers)
#endif  // VALIDATION_LAYERS_ENABLED
          .buildPtr(*physicalDevice);

  const auto [width, height] = window.getFramebufferSize();
  std::shared_ptr<PresentationPlugin> presentationPlugin =
      PresentationPlugin::createPtr(*logicalDevice, surface.getVkSurface(), width, height);
  return {
    std::unique_ptr<GraphicsPlugin>(new GraphicsPlugin(
        std::move(instance), std::move(debugMessenger), std::move(surface),
        std::move(physicalDevice), extendedFeatures, std::move(logicalDevice), presentationPlugin)),
    presentationPlugin};
}

std::unique_ptr<common::GraphicsContext> GraphicsPlugin::createGraphicsContext(
    const platform::System& system, engine::PresentationGraphicsCommunication& cummunicationLayer) {
  auto graphicsContext = GraphicsContext<false>::create(
      _instance, _debugMessenger, _physicalDevice, _logicalDevice, _optionalExtendedFeatures,
      system.getFileLoader(), cummunicationLayer, _presentationPlugin);
  graphicsContext->createPresentingResources(_presentationPlugin->getPresentResources());
  graphicsContext->initializeResources();
  return graphicsContext;
}

}  // namespace graphics::vulkan
