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

// Device independent names of the inputs which actions can be bound to. The type of the enum
// determines the type of the action. The names correspond to the `inputs` section of
// xr/openxr/input_manager/interaction_profiles.yaml.
enum class BooleanInput : uint8_t {
  PRIMARY_CLICK,
  FACE_LOWER,
  FACE_UPPER,
  MENU
};

enum class FloatInput : uint8_t {
  TRIGGER,
  SQUEEZE
};

enum class Vector2dInput : uint8_t {
  THUMBSTICK
};

enum class PoseInput : uint8_t {
  GRIP,
  AIM,
  PALM,
  GAZE
};

enum class HapticOutput : uint8_t {
  HAPTIC
};

// TODO: Refactor.
struct Pose {
  std::tuple<float, float, float> position;
  std::tuple<float, float, float, float> orientation;
};

using Vector2d = std::tuple<float, float>;

// Tag of the haptic actions, which are outputs and do not have any state to read.
struct Haptic {};

}  // namespace xr
