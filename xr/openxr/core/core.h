#pragma once

#include <functional>
#include <openxr/openxr.h>
#include <set>
#include <string>
#include <string_view>

#include "xr/openxr/graphics_context/graphics_api.h"
#include "xr/openxr/platform/platform.h"
#include "xr/openxr/wrapper/instance/instance.h"
#include "xr/openxr/wrapper/system/system.h"

namespace xr::openxr {

class Core {
  Core(Instance&& instance, System&& system, XrViewConfigurationType viewConfigType,
       std::set<std::string, std::less<>>&& enabledExtensions) noexcept;

public:
  ~Core() = default;

  static Core create(const Platform& platform, const GraphicsApi& graphicsApi);

  Core(Core&& other) noexcept = default;

  Core& operator=(Core&& other) noexcept = default;

  XrInstance getXrInstance() const noexcept;

  XrSystemId getXrSystemId() const noexcept;

  XrViewConfigurationType getViewConfigType() const noexcept;

  bool isExtensionEnabled(std::string_view extension) const noexcept;

private:
  Instance _instance;
  System _system;

  XrViewConfigurationType _viewConfigType;

  // Transparent comparator allows to search by std::string_view.
  std::set<std::string, std::less<>> _extensions;
};

}  // namespace xr::openxr
