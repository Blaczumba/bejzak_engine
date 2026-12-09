#include "openxr_wrapper/core/core.h"

#include <cassert>
#include <format>
#include <memory>
#include <ranges>

#ifdef XR_USE_GRAPHICS_API_VULKAN
  #include "openxr_wrapper/graphics_plugin/graphics_plugin_vulkan.h"
#endif
#include "lib/buffer/buffer.h"
#include "openxr_wrapper/util/check.h"

namespace xrw {
namespace {

std::span<const char* const> getGraphicsExtensions() {
#ifdef XR_USE_GRAPHICS_API_VULKAN
  static constexpr const char* graphicsExtensions[] = {XR_KHR_VULKAN_ENABLE2_EXTENSION_NAME};
  return graphicsExtensions;
#endif
  throw std::runtime_error("No supported graphics API detected.");
}

std::unique_ptr<GraphicsPlugin> createGraphicsPlugin(XrInstance instance, XrSystemId system) {
#ifdef XR_USE_GRAPHICS_API_VULKAN
  return GraphicsPluginVulkan::create(instance, system);
#endif
  throw std::runtime_error("No supported graphics API detected.");
}

std::unordered_set<std::string> getSupportedOpenXRExtensions() {
  uint32_t extensionCount;
  CHECK_XRCMD(xrEnumerateInstanceExtensionProperties(nullptr, 0, &extensionCount, nullptr),
              "Failed to xrEnumerateInstanceExtensionProperties.");

  lib::Buffer<XrExtensionProperties> extensions(
      extensionCount, XrExtensionProperties{XR_TYPE_EXTENSION_PROPERTIES});

  CHECK_XRCMD(xrEnumerateInstanceExtensionProperties(
                  nullptr, extensionCount, &extensionCount, extensions.data()),
              "Failed to xrEnumerateInstanceExtensionProperties.");

  std::unordered_set<std::string> extensionSet;
  extensionSet.reserve(extensionCount);

  for (const auto& ext : extensions) {
    extensionSet.emplace(ext.extensionName);
  }

  return extensionSet;
}

std::vector<const char*> mergeExtensions(
    const std::unordered_set<std::string>& supportedExtensions,
    std::span<const char* const> platformExtensions,
    std::span<const char* const> graphicsExtensions, std::span<const char* const> userExtensions) {
  std::vector<const char*> extensions;
  extensions.reserve(platformExtensions.size() + graphicsExtensions.size() + userExtensions.size());
  for (const char* const extension : platformExtensions) {
    if (!supportedExtensions.contains(extension)) {
      throw std::runtime_error(
          std::format("OpenXR does not support {} which is a platform extension.", extension));
    }
    extensions.push_back(extension);
  }
  for (const char* const extension : graphicsExtensions) {
    if (!supportedExtensions.contains(extension)) {
      throw std::runtime_error(
          std::format("OpenXR does not support {} which is a graphics extension.", extension));
    }
    extensions.push_back(extension);
  }
  for (const char* const extension : userExtensions) {
    if (!supportedExtensions.contains(extension)) {
      continue;
    }
    extensions.push_back(extension);
  }
  return extensions;
}

}  // namespace

Core::Core(std::unique_ptr<Platform> platform, Instance&& instance, System&& system,
           std::unique_ptr<GraphicsPlugin> graphicsPlugin, Session&& session,
           std::unordered_set<std::string>&& enabledExtensions) noexcept
  : _platform(std::move(platform)), _instance(std::move(instance)), _system(std::move(system)),
    _graphicsPlugin(std::move(graphicsPlugin)), _session(std::move(session)),
    _extensions(std::move(enabledExtensions)) {}

Core Core::create(common::GraphicsApi graphicsApi, std::unique_ptr<Platform> platform) {
  const std::unordered_set<std::string> supportedExtensions = getSupportedOpenXRExtensions();
  static constexpr const char* userExtensions[] = {XR_EXT_EYE_GAZE_INTERACTION_EXTENSION_NAME};
  std::vector<const char*> extensions = mergeExtensions(
      supportedExtensions, platform->getExtensions(), getGraphicsExtensions(), userExtensions);
  Instance instance = Instance::create("BejzakEngine", platform->getBinding(), extensions);
  System system = System::create(instance.getXrInstance());
  std::unique_ptr<GraphicsPlugin> graphicsPlugin =
      createGraphicsPlugin(instance.getXrInstance(), system.getXrSystemId());
  Session session = Session::create(
      instance.getXrInstance(), system.getXrSystemId(), graphicsPlugin->getBinding());
  return Core(std::move(platform), std::move(instance), std::move(system),
              std::move(graphicsPlugin), std::move(session),
              {extensions.cbegin(), extensions.cend()});
}

Core::Core(Core&& other) noexcept
  : _platform(std::move(other._platform)), _instance(std::move(other._instance)),
    _system(std::move(other._system)), _graphicsPlugin(std::move(other._graphicsPlugin)),
    _session(std::move(other._session)), _extensions(std::move(other._extensions)) {}

Core& Core::operator=(Core&& other) noexcept {
  if (this == &other) {
    return *this;
  }
  _platform = std::move(other._platform);
  _instance = std::move(other._instance);
  _system = std::move(other._system);
  _graphicsPlugin = std::move(other._graphicsPlugin);
  _session = std::move(other._session);
  _extensions = std::move(other._extensions);
  return *this;
}

Platform& Core::getPlatform() const noexcept {
  assert(_platform != nullptr && "Platform cannot be null.");
  return *_platform;
}

XrInstance Core::getXrInstance() const noexcept {
  return _instance.getXrInstance();
}

XrSystemId Core::getXrSystemId() const noexcept {
  return _system.getXrSystemId();
}

GraphicsPlugin& Core::getGraphicsPlugin() const noexcept {
  assert(_graphicsPlugin != nullptr
         && "Graphics Plugin must be initiated during the creation of xrw::Core.");
  return *_graphicsPlugin;
}

XrSession Core::getXrSession() const noexcept {
  return _session.getXrSession();
}

bool Core::isExtensionEnabled(const std::string& extension) const noexcept {
  return _extensions.contains(extension);
}

}  // namespace xrw
