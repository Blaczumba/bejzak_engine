#include "platform/system.h"

#include "platform/file_loader/file_loader.h"

namespace platform {

System::System(const FileLoader& fileLoader) noexcept : _fileLoader(fileLoader) {}

const FileLoader& System::getFileLoader() const noexcept {
  return _fileLoader;
}

}  // namespace platform
