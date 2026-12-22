#include "platform/events_manager/events_manager_glfw.h"

#include <GLFW/glfw3.h>

#include "platform/window/window_glfw.h"

namespace platform {

EventsManagerGlfw::EventsManagerGlfw(const WindowGlfw& window)
  : _window(static_cast<GLFWwindow*>(window.getNativeHandler())) {}

void EventsManagerGlfw::pollEvents() {
  glfwPollEvents();
}

}  // namespace platform
