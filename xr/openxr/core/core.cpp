#include "xr/openxr/core/core.h"

#include <cstdint>
#include <format>
#include <functional>
#include <initializer_list>
#include <openxr/openxr.h>
#include <set>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_set>
#include <utility>
#include <vector>

#include "lib/buffer/buffer.h"
#include "xr/openxr/graphics_context/graphics_api.h"
#include "xr/openxr/platform/platform.h"
#include "xr/openxr/util/check.h"
#include "xr/openxr/wrapper/instance/instance.h"
#include "xr/openxr/wrapper/system/system.h"

namespace xr::openxr {
namespace {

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

XrViewConfigurationType getFirstSupportedViewConfigType(
    XrInstance instance, XrSystemId system,
    std::initializer_list<XrViewConfigurationType> viewConfigTypes) {
  for (XrViewConfigurationType viewConfigType : viewConfigTypes) {
    XrViewConfigurationProperties viewConfigProperties{XR_TYPE_VIEW_CONFIGURATION_PROPERTIES};
    if (xrGetViewConfigurationProperties(instance, system, viewConfigType, &viewConfigProperties)
        == XR_SUCCESS) {
      return viewConfigType;
    }
  }
  throw std::runtime_error("Could not find the supportded XrViewConfigurationType.");
}

}  // namespace

Core::Core(Instance&& instance, System&& system, XrViewConfigurationType viewConfigType,
           std::set<std::string, std::less<>>&& enabledExtensions) noexcept
  : _instance(std::move(instance)), _system(std::move(system)), _viewConfigType(viewConfigType),
    _extensions(std::move(enabledExtensions)) {}

Core Core::create(const Platform& platform, const GraphicsApi& graphicsApi) {
  const std::unordered_set<std::string> supportedExtensions = getSupportedOpenXRExtensions();
  static constexpr const char* userExtensions[] = {XR_EXT_EYE_GAZE_INTERACTION_EXTENSION_NAME};
  std::vector<const char*> extensions = mergeExtensions(
      supportedExtensions, platform.getExtensions(), graphicsApi.getExtensions(), userExtensions);
  Instance instance = Instance::create("BejzakEngine", platform.getBinding(), extensions);
  System system = System::create(instance.getXrInstance());
  XrViewConfigurationType viewConfigType = getFirstSupportedViewConfigType(
      instance.getXrInstance(), system.getXrSystemId(),
      {XR_VIEW_CONFIGURATION_TYPE_PRIMARY_QUAD_VARJO, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO,
       XR_VIEW_CONFIGURATION_TYPE_PRIMARY_MONO});
  return Core(std::move(instance), std::move(system), viewConfigType,
              {extensions.cbegin(), extensions.cend()});
}

XrInstance Core::getXrInstance() const noexcept {
  return _instance.getXrInstance();
}

XrSystemId Core::getXrSystemId() const noexcept {
  return _system.getXrSystemId();
}

XrViewConfigurationType Core::getViewConfigType() const noexcept {
  return _viewConfigType;
}

bool Core::isExtensionEnabled(std::string_view extension) const noexcept {
  return _extensions.contains(extension);
}

}  // namespace xr::openxr
