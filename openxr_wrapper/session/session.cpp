#include "session.h"

#include <cassert>
#include <openxr/openxr.h>
#include <memory>

#include "openxr_wrapper/util/check.h"

namespace xrw {

Session::Session(XrSession session) noexcept : _session(session) {}

Session::~Session() {
  if (_session != XR_NULL_HANDLE) {
    xrDestroySession(_session);
  }
}

Session Session::create(XrInstance instance, XrSystemId systemId, const XrBaseInStructure* graphicsBinding) {
  assert(instance != XR_NULL_HANDLE && "Session cannot be created with null XrInstance.");
  assert(systemId != XR_NULL_SYSTEM_ID && "Session cannot be created with null XrSystemId.");
  const XrSessionCreateInfo create_info = {
      .type = XR_TYPE_SESSION_CREATE_INFO,
      .next = graphicsBinding,
      .systemId = systemId};

  XrSession session;
  CHECK_XRCMD(xrCreateSession(instance, &create_info, &session),
              "Failed to create XrSession.");
  return Session(session);
}

std::unique_ptr<Session> Session::createPtr(XrInstance instance, XrSystemId systemId, const XrBaseInStructure* graphicsBinding) {
  assert(instance != XR_NULL_HANDLE && "Session cannot be created with null XrInstance.");
  assert(systemId != XR_NULL_SYSTEM_ID && "Session cannot be created with null XrSystemId.");
  const XrSessionCreateInfo create_info = {
    .type = XR_TYPE_SESSION_CREATE_INFO,
    .next = graphicsBinding,
    .systemId = systemId};

  XrSession session;
  CHECK_XRCMD(xrCreateSession(instance, &create_info, &session),
              "Failed to create XrSession.");
  return std::unique_ptr<Session>(new Session(session));
}

Session::Session(Session&& other) noexcept : _session(std::exchange(other._session, XR_NULL_HANDLE)) {}

Session& Session::operator=(Session&& other) noexcept {
  if (this == &other) {
    return *this;
  }

  _session = std::exchange(other._session, XR_NULL_HANDLE);
  return *this;
}

XrSession Session::getXrSession() const {
  return _session;
}

}  // namespace xrw
