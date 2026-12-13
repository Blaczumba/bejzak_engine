#include "platform/system.h"

#include <cassert>
#include <memory>

namespace platform {

System::System(const platform::Window& window, const FileLoader& fileLoader) noexcept
  : _window(window), _fileLoader(fileLoader) {}

const platform::Window& System::getWindow() const noexcept {
  return _window;
}

const FileLoader& System::getFileLoader() const noexcept {
  return _fileLoader;
}

}  // namespace platform
