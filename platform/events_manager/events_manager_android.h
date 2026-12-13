#pragma once
#include <android_native_app_glue.h>
#include <functional>

#include "platform/events_manager/events_manager.h"

namespace platform {

class EventsManagerAndroid final : public EventsManager {
public:
  EventsManagerAndroid(android_app& app, std::function<bool()>&& timeout);

  ~EventsManagerAndroid() override = default;

  void pollEvents() override;

private:
  android_app& _app;

  const std::function<bool()> _timeout;
};

}  // namespace platform
