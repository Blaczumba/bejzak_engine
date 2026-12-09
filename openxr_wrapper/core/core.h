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
  Core(std::unique_ptr<Platform> platform, Instance&& instance, System&& system,
       std::unique_ptr<GraphicsPlugin> graphicsPlugin, Session&& session,
       std::unordered_set<std::string>&& enabledExtensions) noexcept;

public:
  ~Core() = default;

  static Core create(common::GraphicsApi graphicsApi, std::unique_ptr<Platform> platform);

  Core(Core&& other) noexcept;

  Core& operator=(Core&& other) noexcept;

  Platform& getPlatform() const noexcept;

  XrInstance getXrInstance() const noexcept;

  XrSystemId getXrSystemId() const noexcept;

  GraphicsPlugin& getGraphicsPlugin() const noexcept;

  XrSession getXrSession() const noexcept;

  bool isExtensionEnabled(const std::string& extension) const noexcept;

private:
  std::unique_ptr<Platform> _platform;
  Instance _instance;
  System _system;
  std::unique_ptr<GraphicsPlugin> _graphicsPlugin;
  Session _session;

  std::unordered_set<std::string> _extensions;
};

}  // namespace xrw
