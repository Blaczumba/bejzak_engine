#include "xr/openxr/graphics_context/graphics_api_vulkan.h"

#include <memory>
#include <openxr/openxr.h>
#include <span>
#include <vulkan/vulkan.h>  // Vulkan needs to be included before openxr_platform.h
#include <openxr/openxr_platform.h>

#include "xr/openxr/graphics_context/graphics_context.h"
#include "xr/openxr/graphics_context/graphics_context_vulkan.h"

namespace xr::openxr {

std::span<const char* const> GraphicsApiVulkan::getExtensions() const {
  static constexpr const char* extensions[] = {XR_KHR_VULKAN_ENABLE2_EXTENSION_NAME};
  return extensions;
}

std::unique_ptr<GraphicsContext> GraphicsApiVulkan::createContext(
    XrInstance instance, XrSystemId systemId) const {
  return std::make_unique<GraphicsContextVulkan>(instance, systemId);
}

}  // namespace xr::openxr
