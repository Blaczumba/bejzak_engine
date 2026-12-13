#pragma once

#include <GLFW/glfw3.h>

#include "platform/events_manager/events_manager.h"

namespace platform {

class EventsManagerGlfw : public EventsManager {
public:
  EventsManagerGlfw(GLFWwindow* window);

  ~EventsManagerGlfw() override = default;

  void pollEvents() override;

private:
  GLFWwindow* _window = nullptr;
};

}  // namespace platform
