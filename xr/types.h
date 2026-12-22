#pragma once

#include <cstdint>
#include <tuple>

namespace xr {

enum class ReferenceSpaceType {
  VIEW,
  LOCAL,
  STAGE,
};

enum class ActionType {
  BOOLEAN,
  FLOAT,
  VECTOR2D,
  POSE,
  HAPTIC
};

enum class SubactionPath : uint8_t {
  HEAD,
  HAND_LEFT,
  HAND_RIGHT,
  GAMEPAD
};

// TODO: Refactor.
struct Pose {
  std::tuple<float, float, float> position;
  std::tuple<float, float, float, float> orientation;
};

}  // namespace xr
