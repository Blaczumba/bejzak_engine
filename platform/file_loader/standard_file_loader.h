#pragma once

#include <cstddef>
#include <memory>
#include <string>
#include <string_view>

#include "lib/buffer/buffer.h"
#include "platform/file_loader/file_loader.h"

namespace platform {

class StandardFileLoader : public FileLoader {
public:
  lib::Buffer<std::byte> loadFileToBuffer(std::string_view filePath) const override;

  std::string loadFileToString(std::string_view filePath) const override;

  ~StandardFileLoader() override = default;
};

}  // namespace platform
