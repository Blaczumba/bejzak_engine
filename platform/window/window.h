#pragma once
#include <functional>
#include <memory>
#include <span>

#include "common/util/types.h"

namespace platform {

class Window {
public:
  virtual ~Window() = default;

  virtual bool shouldClose() const = 0;

  virtual void pollEvents() = 0;

  virtual Extent2D getFramebufferSize() const = 0;

  virtual std::span<const char* const> getVulkanExtensions() const = 0;

  virtual void* getNativeHandler() const = 0;
};

}  // namespace platform
