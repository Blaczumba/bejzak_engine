#include "platform/window/window_android.h"

#include <android_native_app_glue.h>
#include <span>

namespace platform {

WindowAndroid::WindowAndroid(android_app& app, std::function<bool()>&& timeout) noexcept
  : _app(app), _timeout(std::move(timeout)) {}

bool WindowAndroid::shouldClose() const {
  return _app.destroyRequested != 0;
}

void WindowAndroid::pollEvents() {
  int events;
  struct android_poll_source* source;
  while (true) {
    if (ALooper_pollOnce(_timeout() && !shouldClose() ? -1 : 0, nullptr, &events, (void**)&source)
        < 0) {
      break;
    }

    if (source != nullptr) {
      source->process(&_app, source);
    }
  }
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
