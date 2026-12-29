#include "xr/openxr/graphics_context/graphics_context_factory.h"

#include <memory>
#include <openxr/openxr.h>
#include <span>
#include <stdexcept>

#include "xr/openxr/graphics_context/graphics_context.h"

#ifdef XR_USE_GRAPHICS_API_VULKAN
  #include <vulkan/vulkan.h>
  // openxr_platform.h needs the Vulkan types to be declared first.
  #include <openxr/openxr_platform.h>

  #include "xr/openxr/graphics_context/graphics_context_vulkan.h"
#endif

namespace xr::openxr {

std::span<const char* const> getGraphicsExtensions() {
#ifdef XR_USE_GRAPHICS_API_VULKAN
  static constexpr const char* graphicsExtensions[] = {XR_KHR_VULKAN_ENABLE2_EXTENSION_NAME};
#else
  throw std::runtime_error("No supported graphics API detected.");
#endif
  return graphicsExtensions;
}

std::unique_ptr<GraphicsContext> createGraphicsContext(XrInstance instance, XrSystemId system) {
#ifdef XR_USE_GRAPHICS_API_VULKAN
  return std::make_unique<GraphicsContextVulkan>(instance, system);
#endif
  throw std::runtime_error("No supported graphics API detected.");
}

}  // namespace xr::openxr
