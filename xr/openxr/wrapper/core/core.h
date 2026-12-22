#pragma once

#include <openxr/openxr.h>
#include <string>
#include <unordered_set>

#include "xr/openxr/wrapper/instance/instance.h"
#include "xr/openxr/wrapper/platform/platform.h"
#include "xr/openxr/wrapper/system/system.h"

namespace xr::openxr {

class Core {
  Core(Instance&& instance, System&& system, XrViewConfigurationType viewConfigType,
       std::unordered_set<std::string>&& enabledExtensions) noexcept;

public:
  ~Core() = default;

  static Core create(const Platform& platform);

  Core(Core&& other) noexcept;

  Core& operator=(Core&& other) noexcept;

  XrInstance getXrInstance() const noexcept;

  XrSystemId getXrSystemId() const noexcept;

  XrViewConfigurationType getViewConfigType() const noexcept;

  bool isExtensionEnabled(const std::string& extension) const noexcept;

private:
  Instance _instance;
  System _system;

  XrViewConfigurationType _viewConfigType;

  std::unordered_set<std::string> _extensions;
};

}  // namespace xr::openxr
