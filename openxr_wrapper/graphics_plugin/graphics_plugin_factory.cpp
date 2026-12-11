#include "openxr_wrapper/graphics_plugin/graphics_plugin_factory.h"

#include <exception>
#include <span>

#ifdef XR_USE_GRAPHICS_API_VULKAN
  #include "openxr_wrapper/graphics_plugin/graphics_plugin_vulkan.h"
#endif

namespace xrw {

std::span<const char* const> getGraphicsExtensions() {
#ifdef XR_USE_GRAPHICS_API_VULKAN
  static constexpr const char* graphicsExtensions[] = {XR_KHR_VULKAN_ENABLE2_EXTENSION_NAME};
#else
  throw std::runtime_error("No supported graphics API detected.");
#endif
  return graphicsExtensions;
}

std::unique_ptr<GraphicsPlugin> createGraphicsPlugin(XrInstance instance, XrSystemId system) {
#ifdef XR_USE_GRAPHICS_API_VULKAN
  return GraphicsPluginVulkan::create(instance, system);
#endif
  throw std::runtime_error("No supported graphics API detected.");
}

}  // namespace xrw
