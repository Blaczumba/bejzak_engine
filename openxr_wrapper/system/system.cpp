#include "system.h"

#include <cassert>
#include <memory>
#include <openxr/openxr.h>

#include "openxr_wrapper/util/check.h"

namespace xrw {

System::System(XrSystemId systemId) noexcept : _systemId(systemId) {}

System System::create(XrInstance instance) {
  assert(instance != XR_NULL_HANDLE && "System cannot be created with null XrInstance.");
  XrSystemGetInfo systemInfo = {
      .type = XR_TYPE_SYSTEM_GET_INFO,
      .formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY,
  };

  XrSystemId systemId;
  CHECK_XRCMD(xrGetSystem(instance, &systemInfo, &systemId),
              "Failed to create XrSystemId.");
  return System(systemId);
}

std::unique_ptr<System> System::createPtr(XrInstance instance) {
  assert(instance != XR_NULL_HANDLE && "System cannot be created with null XrInstance.");
  XrSystemGetInfo systemInfo = {
    .type = XR_TYPE_SYSTEM_GET_INFO,
    .formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY,
  };

  XrSystemId systemId;
  CHECK_XRCMD(xrGetSystem(instance, &systemInfo, &systemId),
              "Failed to create XrSystemId.");
  return std::unique_ptr<System>(new System(systemId));
}

XrSystemId System::getXrSystemId() const {
  return _systemId;
}

}  // namespace xrw
