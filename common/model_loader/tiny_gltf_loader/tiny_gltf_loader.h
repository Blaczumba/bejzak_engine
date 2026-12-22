#pragma once

#ifdef __ANDROID__
  #include <android/asset_manager.h>
#endif
#include <string>
#include <vector>

#include "common/abstractions/asset_manager.h"
#include "common/model_loader/model_loader.h"
#include "platform/file_loader/file_loader.h"

namespace common {

#ifdef __ANDROID__
void setAssetmanager(AAssetManager* assetManager);
#endif

std::vector<AssetData> LoadGltfFromFile(
    AssetManager& assetManager, const platform::FileLoader& fileLoader,
    const std::string& filePath);

std::vector<AssetData> LoadGltfFromString(
    AssetManager& assetManager, const platform::FileLoader& fileLoader,
    const std::string& dataString, const std::string& baseDir);

}  // namespace common
