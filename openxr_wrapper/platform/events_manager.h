#pragma once

#include "platform/events_manager/events_manager.h"

#include <openxr/openxr.h>

#include "openxr_wrapper/core/core.h"
#include "openxr_wrapper/session/session.h"

namespace xrw {

class EventsManager : public platform::EventsManager {
 public:
  EventsManager(const Core& core, const Session& session,
                platform::EventsManager& systemEventsManager);

  void pollEvents() override;

  bool isSessionRunning() const noexcept;

  bool isSessionFocused() const noexcept;

 private:
  void pollXrEvents();
  const XrEventDataBaseHeader* tryReadNextEvent();
  void handleSessionStateChange(const XrEventDataSessionStateChanged& event);

  const Core& _core;
  const Session& _session;

  platform::EventsManager& _systemEventsManager;

  XrEventDataBuffer _eventDataBuffer{};
  bool _sessionRunning = false;
  bool _sessionFocused = false;
};

}  // namespace xrw