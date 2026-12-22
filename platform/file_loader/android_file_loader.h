#pragma once

#include <android/asset_manager.h>
#include <cstddef>
#include <string>
#include <string_view>

#include "lib/buffer/buffer.h"
#include "platform/file_loader/file_loader.h"

namespace platform {

class AndroidFileLoader : public FileLoader {
public:
  AndroidFileLoader(AAssetManager* assetManager);

  ~AndroidFileLoader() override = default;

  lib::Buffer<std::byte> loadFileToBuffer(std::string_view filePath) const override;

  std::string loadFileToString(std::string_view filePath) const override;

private:
  AAssetManager* _assetManager;
};

}  // namespace platform
