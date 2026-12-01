#pragma once

namespace system {

class Platform {
 public:
  virtual void pollEvents() = 0;

  virtual bool shouldClose() = 0;
};

}  // namespace system