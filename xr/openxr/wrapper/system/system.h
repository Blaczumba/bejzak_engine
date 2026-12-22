#pragma once

#include <memory>
#include <openxr/openxr.h>

namespace xr::openxr {

class System {
  System(XrSystemId systemId) noexcept;

public:
  ~System() = default;

  static System create(XrInstance instance);

  static std::unique_ptr<System> createPtr(XrInstance instance);

  XrSystemId getXrSystemId() const;

private:
  XrSystemId _systemId = XR_NULL_SYSTEM_ID;
};

}  // namespace xr::openxr
