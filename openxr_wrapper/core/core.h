#pragma once

#include <memory>
#include <string>
#include <unordered_set>

#include "openxr_wrapper/graphics_plugin/graphics_plugin.h"
#include "openxr_wrapper/instance/instance.h"
#include "openxr_wrapper/platform/platform.h"
#include "openxr_wrapper/session/session.h"
#include "openxr_wrapper/system/system.h"

namespace xrw {

class Core {
  Core(Instance&& instance, System&& system, Session&& session,
       std::unordered_set<std::string>&& enabledExtensions) noexcept;

public:
  ~Core() = default;

  static Core create(const Platform& platform, const XrBaseInStructure& graphicsBinding);

  Core(Core&& other) noexcept;

  Core& operator=(Core&& other) noexcept;

  XrInstance getXrInstance() const noexcept;

  XrSystemId getXrSystemId() const noexcept;

  XrSession getXrSession() const noexcept;

  bool isExtensionEnabled(const std::string& extension) const noexcept;

private:
  Instance _instance;
  System _system;
  Session _session;

  std::unordered_set<std::string> _extensions;
};

}  // namespace xrw
