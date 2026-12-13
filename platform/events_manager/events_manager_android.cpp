#include "platform/events_manager/events_manager_android.h"

namespace platform {

EventsManagerAndroid::EventsManagerAndroid(android_app& app, std::function<bool()>&& timeout)
  : _app(app), _timeout(std::move(timeout)) {}

void EventsManagerAndroid::pollEvents() override {
  int events;
  struct android_poll_source* source;
  while (true) {
    if (ALooper_pollOnce(_timeout() && !shouldClose() ? -1 : 0, nullptr, &events, (void**)&source)
        < 0) {
      break;
    }

    if (source != nullptr) {
      source->process(&_app, source);
    }
  }
}

}  // namespace platform
