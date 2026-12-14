#pragma once
#include <android_native_app_glue.h>
#include <functional>

#include "platform/events_manager/events_manager.h"

namespace platform {

class EventsManagerAndroid final : public EventsManager {
public:
  EventsManagerAndroid(android_app& app);

  ~EventsManagerAndroid() override = default;

  void pollEvents() override;

  void setTimeoutPredicate(std::function<bool()>&& predicate) noexcept;

private:
  android_app& _app;

  std::function<bool()> _timeout = [] {
    return false;
  };
};

}  // namespace platform
