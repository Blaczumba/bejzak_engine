#pragma once

#include <glm/glm.hpp>
#include <memory>
#include <string>

#include "graphics/asset_manager.h"

namespace common {

struct ImageID {
  std::shared_ptr<const graphics::AssetManager::ImageData> imageData;
  std::string path;
};

struct AssetData {
  std::shared_ptr<const graphics::AssetManager::VertexData> vertexData;
  glm::mat4 model;

  ImageID diffuseTexture;
  ImageID normalTexture;
  ImageID metallicRoughnessTexture;
};

class ModelLoader {
public:
  ~ModelLoader() = default;
};

}  // namespace common
