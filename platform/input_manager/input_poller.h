#pragma once

namespace platform {

class InputPoller {
 public:
  virtual void pollInputEventsAndActions() = 0;
};

}  // namespace platform