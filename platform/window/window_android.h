#pragma once

#include <android_native_app_glue.h>
#include <span>

#include "platform/window/window.h"

namespace platform {

class WindowAndroid final : public Window {
public:
  WindowAndroid(android_app& app, std::function<bool()>&& timeout) noexcept;

  ~WindowAndroid() override = default;

  bool shouldClose() const override;

  void pollEvents() override;

  Extent2D getFramebufferSize() const override;

  std::span<const char* const> getVulkanExtensions() const override;

  void* getNativeHandler() const override;

private:
  android_app& _app;

  const std::function<bool()> _timeout;
};

}  // namespace platform
