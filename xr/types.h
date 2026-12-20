#pragma once

#include <tuple>

namespace xr {

enum class ReferenceSpaceType {
  VIEW,
  LOCAL,
  STAGE,
};

// TODO: Refactor.
struct Pose {
  std::tuple<float, float, float> position;
  std::tuple<float, float, float, float> orientation;
};

}  // namespace xr