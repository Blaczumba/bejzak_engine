#pragma once

#include <openxr/openxr.h>
#include <span>

namespace xr::openxr {

class Platform {
public:
  virtual ~Platform() = default;

  virtual const XrBaseInStructure* getBinding() const = 0;

  virtual std::span<const char* const> getExtensions() const = 0;
};

}  // namespace xr::openxr
