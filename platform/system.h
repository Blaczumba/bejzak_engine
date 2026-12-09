#pragma once

#include <memory>

#include "platform/file_loader/file_loader.h"

namespace platform {

// TODO: Probably it should be abstract class.
class System {
public:
  System(std::unique_ptr<FileLoader> fileLoader) noexcept;

  const FileLoader& getFileLoader() const noexcept;

private:
  std::unique_ptr<FileLoader> _fileLoader;
};

}  // namespace platform
