#pragma once

#include <cstdint>
#include <glm/glm.hpp>

namespace common {

struct CameraContext {
  glm::vec3 position;
  glm::mat4 view;
  glm::mat4 proj;
  glm::vec3 viewDir;
};

struct PresentResources {
  int64_t imageFormat;
  uint32_t width;
  uint32_t height;
  uint32_t numLayers;
  const void* imageViews;  // Type erasure.
  uint32_t imageViewsCount;
  bool multiview;
};

}  // namespace common
