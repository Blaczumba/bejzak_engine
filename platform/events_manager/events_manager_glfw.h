#pragma once

#include <GLFW/glfw3.h>

#include "platform/events_manager/events_manager.h"
#include "platform/window/window_glfw.h"

namespace platform {

class EventsManagerGlfw : public EventsManager {
public:
  EventsManagerGlfw(const WindowGlfw& window);

  ~EventsManagerGlfw() override = default;

  void pollEvents() override;

private:
  GLFWwindow* _window = nullptr;
};

}  // namespace platform
