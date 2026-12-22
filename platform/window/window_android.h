#pragma once

#include <android_native_app_glue.h>
#include <functional>
#include <span>

#include "common/util/types.h"
#include "platform/window/window.h"

namespace platform {

class WindowAndroid final : public Window {
public:
  WindowAndroid(android_app& app) noexcept;

  ~WindowAndroid() override = default;

  bool shouldClose() const override;

  Extent2D getFramebufferSize() const override;

  std::span<const char* const> getVulkanExtensions() const override;

  void* getNativeHandler() const override;

private:
  // TODO: Change to AndroidWindow.
  android_app& _app;

  const std::function<bool()> _timeout;
};

}  // namespace platform
