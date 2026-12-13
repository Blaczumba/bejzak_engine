#pragma once

namespace platform {

class EventsManager {
public:
  virtual ~EventsManager() = default;

  virtual void pollEvents() = 0;
};

}  // namespace platform
