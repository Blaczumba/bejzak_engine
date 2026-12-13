#include "platform/events_manager/events_manager_glfw.h"

namespace platform {

EventsManagerGlfw::EventsManagerGlfw(GLFWwindow* window) : _window(window) {}

void EventsManagerGlfw::pollEvents() {
  glfwPollEvents();
}

}  // namespace platform
