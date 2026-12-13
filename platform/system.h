#pragma once

#include <memory>

#include "platform/events_manager/events_manager.h"
#include "platform/file_loader/file_loader.h"
#include "platform/window/window.h"

namespace platform {

// TODO: Probably it should be abstract class.
class System {
public:
  System(const platform::Window& window, const FileLoader& fileLoader) noexcept;

  const platform::Window& getWindow() const noexcept;

  const FileLoader& getFileLoader() const noexcept;

private:
  const platform::Window& _window;
  const FileLoader& _fileLoader;
};

}  // namespace platform
