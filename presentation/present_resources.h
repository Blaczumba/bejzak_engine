#pragma once

#include <cstdint>

namespace presentation {

struct PresentResources {
  int64_t imageFormat;
  uint32_t width;
  uint32_t height;
  uint32_t numLayers;
  const void* imageViews;  // Type erasure.
  uint32_t imageViewsCount;
  bool multiview;
};

}  // namespace presentation
