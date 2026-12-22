#include "xr/openxr/wrapper/platform/events_manager.h"

#include <openxr/openxr.h>

#include "platform/events_manager/events_manager.h"
#include "xr/openxr/wrapper/core/core.h"
#include "xr/openxr/wrapper/session/session.h"
// #include <spdlog/spdlog.h>

namespace xr::openxr {

EventsManager::EventsManager(
    const Core& core, const Session& session, platform::EventsManager& systemEventsManager)
  : _core(core), _session(session), _systemEventsManager(systemEventsManager) {}

void EventsManager::pollEvents() {
  do {
    _systemEventsManager.pollEvents();
    pollXrEvents();
  } while (!_sessionRunning);
}

bool EventsManager::isSessionRunning() const noexcept {
  return _sessionRunning;
}

bool EventsManager::isSessionFocused() const noexcept {
  return _sessionFocused;
}

XrSession EventsManager::getXrSession() const noexcept {
  return _session.getXrSession();
}

void EventsManager::pollXrEvents() {
  while (const XrEventDataBaseHeader* event = tryReadNextEvent()) {
    switch (event->type) {
      case XR_TYPE_EVENT_DATA_EVENTS_LOST:
        {
          const auto& eventsLost = reinterpret_cast<const XrEventDataEventsLost&>(*event);
          // spdlog::warn("{} events lost", eventsLost.lostEventCount);
          break;
        }
      case XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING:
        {
          const auto& lossPending = reinterpret_cast<const XrEventDataInstanceLossPending&>(*event);
          // spdlog::warn("XrEventDataInstanceLossPending by {}", lossPending.lossTime);
          return;
        }
      case XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED:
        handleSessionStateChange(reinterpret_cast<const XrEventDataSessionStateChanged&>(*event));
        break;
      default:
        // spdlog::debug("Ignoring event type {}", static_cast<int>(event->type));
        break;
    }
  }
}

const XrEventDataBaseHeader* EventsManager::tryReadNextEvent() {
  _eventDataBuffer.type = XR_TYPE_EVENT_DATA_BUFFER;
  _eventDataBuffer.next = nullptr;

  const XrResult result = xrPollEvent(_core.getXrInstance(), &_eventDataBuffer);
  if (result == XR_SUCCESS) {
    return reinterpret_cast<const XrEventDataBaseHeader*>(&_eventDataBuffer);
  }
  if (result != XR_EVENT_UNAVAILABLE) {
    // spdlog::error("xrPollEvent failed: {}", static_cast<int>(result));
  }
  return nullptr;
}

void EventsManager::handleSessionStateChange(const XrEventDataSessionStateChanged& event) {
  const XrSession session = _session.getXrSession();
  if (event.session != XR_NULL_HANDLE && event.session != session) {
    // spdlog::error("XrEventDataSessionStateChanged for unknown session");
    return;
  }

  _sessionFocused = (event.state == XR_SESSION_STATE_FOCUSED);

  switch (event.state) {
    case XR_SESSION_STATE_READY:
      {
        const XrSessionBeginInfo beginInfo{
          .type = XR_TYPE_SESSION_BEGIN_INFO,
          .next = nullptr,
          .primaryViewConfigurationType = _core.getViewConfigType()};
        xrBeginSession(session, &beginInfo);
        _sessionRunning = true;
        break;
      }
    case XR_SESSION_STATE_STOPPING:
      _sessionRunning = false;
      xrEndSession(session);
      break;
    default:
      break;
  }
}

}  // namespace xr::openxr
