#include "surface.h"

#include <utility>
#include <vulkan/vulkan.h>

#include "common/util/engine_exception.h"
#include "graphics/vulkan/wrapper/instance/instance.h"
#include "graphics/vulkan/wrapper/util/check.h"
#include "platform/window/window.h"

#if (defined(WIN32) || defined(__unix__)) && !defined(ANDROID)
  #include <GLFW/glfw3.h>

  #include "platform/window/window_glfw.h"
#endif

namespace graphics::vulkan {

Surface::Surface(VkSurfaceKHR surface, const Instance& instance) noexcept
  : _surface(surface), _instance(&instance) {}

Surface Surface::create(const Instance& instance, const platform::Window& window) {
#if (defined(WIN32) || defined(__unix__)) && !defined(ANDROID)
  if (dynamic_cast<const platform::WindowGlfw*>(&window) != nullptr) {
    VkSurfaceKHR surface;
    CHECK_VKCMD(glfwCreateWindowSurface(
                    instance.getVkInstance(), static_cast<GLFWwindow*>(window.getNativeHandler()),
                    nullptr, &surface),
                "Failed to create VkSurfaceKHR.");
    return Surface(surface, instance);
  }
#endif
  throw EngineException("Failed to recognize window type for surface creation.");
}

Surface::Surface(Surface&& other) noexcept
  : _surface(std::exchange(other._surface, VK_NULL_HANDLE)),
    _instance(std::exchange(other._instance, nullptr)) {}

Surface& Surface::operator=(Surface&& other) noexcept {
  if (this == &other) {
    return *this;
  }

  if (_surface != VK_NULL_HANDLE) {
    vkDestroySurfaceKHR(_instance->getVkInstance(), _surface, nullptr);
  }

  _surface = std::exchange(other._surface, VK_NULL_HANDLE);
  _instance = std::exchange(other._instance, nullptr);
  return *this;
}

Surface::~Surface() {
  if (_surface != VK_NULL_HANDLE) {
    vkDestroySurfaceKHR(_instance->getVkInstance(), _surface, nullptr);
  }
}

VkSurfaceKHR Surface::getVkSurface() const noexcept {
  return _surface;
}

}  // namespace graphics::vulkan
