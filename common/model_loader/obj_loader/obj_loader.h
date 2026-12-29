#pragma once

#include <string>

#include "common/model_loader/model_loader.h"
#include "graphics/asset_manager.h"

namespace common {

AssetData loadObj(
    graphics::AssetManager& assetManager, const std::string& name, std::string& stringData);

}  // namespace common
