#include "platform/window/window_android.h"

#include <android/native_window.h>
#include <android_native_app_glue.h>
#include <cstdint>
#include <span>

#include "common/util/types.h"

namespace platform {

WindowAndroid::WindowAndroid(android_app& app) noexcept : _app(app) {}

bool WindowAndroid::shouldClose() const {
  return _app.destroyRequested != 0;
}

Extent2D WindowAndroid::getFramebufferSize() const {
  return {static_cast<uint32_t>(ANativeWindow_getWidth(_app.window)),
          static_cast<uint32_t>(ANativeWindow_getHeight(_app.window))};
}

std::span<const char* const> WindowAndroid::getVulkanExtensions() const {
  static constexpr const char* extensions[] = {"VK_KHR_surface", "VK_KHR_android_surface"};
  return extensions;
}

void* WindowAndroid::getNativeHandler() const {
  return _app.window;
}

}  // namespace platform
