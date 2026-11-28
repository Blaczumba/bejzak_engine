#pragma once

#include <openxr/openxr.h>
#include <span>
#include <string_view>

namespace xrw {

class Platform {
public:
  virtual const XrBaseInStructure* getBinding() const = 0;

  virtual std::span<const char* const> getExtensions() const = 0;

  virtual bool shouldClose() const = 0;

  virtual void pollPlatformEvents(bool applicationRunning) = 0;

  virtual ~Platform() = default;
};

}  // namespace xrw
