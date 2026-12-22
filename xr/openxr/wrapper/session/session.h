#pragma once

#include <memory>
#include <openxr/openxr.h>

namespace xr::openxr {

class Session {
  Session(XrSession session) noexcept;

public:
  ~Session();

  static Session create(
      XrInstance instance, XrSystemId systemId, const XrBaseInStructure& graphicsBinding);

  static std::unique_ptr<Session> createPtr(
      XrInstance instance, XrSystemId systemId, const XrBaseInStructure& graphicsBinding);

  Session(Session&& other) noexcept;

  Session& operator=(Session&& other) noexcept;

  XrSession getXrSession() const;

private:
  XrSession _session = XR_NULL_HANDLE;
};

}  // namespace xr::openxr
