#include "platform/events_manager/events_manager_android.h"

#include <android/looper.h>
#include <android_native_app_glue.h>
#include <functional>
#include <utility>

namespace platform {

EventsManagerAndroid::EventsManagerAndroid(android_app& app) : _app(app) {}

void EventsManagerAndroid::pollEvents() {
  int events;
  struct android_poll_source* source;
  while (true) {
    if (ALooper_pollOnce(_timeout() ? -1 : 0, nullptr, &events, (void**)&source) < 0) {
      break;
    }

    if (source != nullptr) {
      source->process(&_app, source);
    }
  }
}

void EventsManagerAndroid::setTimeoutPredicate(std::function<bool()>&& predicate) noexcept {
  _timeout = std::move(predicate);
}

}  // namespace platform
