#pragma once

#include <openxr/openxr.h>
#include <stdexcept>
#include <string_view>

#include "xr/types.h"

namespace xr::openxr {

constexpr XrReferenceSpaceType translateReferenceType(ReferenceSpaceType type) {
  switch (type) {
    case ReferenceSpaceType::LOCAL:
      return XR_REFERENCE_SPACE_TYPE_LOCAL;
    case ReferenceSpaceType::VIEW:
      return XR_REFERENCE_SPACE_TYPE_VIEW;
    case ReferenceSpaceType::STAGE:
      return XR_REFERENCE_SPACE_TYPE_STAGE;
    default:
      throw std::runtime_error("Unrecognized ReferenceSpaceType.");
  }
}

constexpr const char* translateSubactionPath(SubactionPath subactionPath) {
  switch (subactionPath) {
    case SubactionPath::HEAD:
      return "/user/head";
    case SubactionPath::HAND_LEFT:
      return "/user/hand/left";
    case SubactionPath::HAND_RIGHT:
      return "/user/hand/right";
    case SubactionPath::GAMEPAD:
      return "/user/gamepad";
    default:
      throw std::runtime_error("Unrecognized SubactionPath.");
  }
}

// Names of the inputs used in interaction_profiles.yaml.
constexpr std::string_view translateInput(BooleanInput input) {
  switch (input) {
    case BooleanInput::PRIMARY_CLICK:
      return "primary_click";
    case BooleanInput::FACE_LOWER:
      return "face_lower";
    case BooleanInput::FACE_UPPER:
      return "face_upper";
    case BooleanInput::MENU:
      return "menu";
    default:
      throw std::runtime_error("Unrecognized BooleanInput.");
  }
}

constexpr std::string_view translateInput(FloatInput input) {
  switch (input) {
    case FloatInput::TRIGGER:
      return "trigger";
    case FloatInput::SQUEEZE:
      return "squeeze";
    default:
      throw std::runtime_error("Unrecognized FloatInput.");
  }
}

constexpr std::string_view translateInput(Vector2dInput input) {
  switch (input) {
    case Vector2dInput::THUMBSTICK:
      return "thumbstick";
    default:
      throw std::runtime_error("Unrecognized Vector2dInput.");
  }
}

constexpr std::string_view translateInput(PoseInput input) {
  switch (input) {
    case PoseInput::GRIP:
      return "grip_pose";
    case PoseInput::AIM:
      return "aim_pose";
    case PoseInput::PALM:
      return "palm_pose";
    case PoseInput::GAZE:
      return "gaze_pose";
    default:
      throw std::runtime_error("Unrecognized PoseInput.");
  }
}

constexpr std::string_view translateInput(HapticOutput output) {
  switch (output) {
    case HapticOutput::HAPTIC:
      return "haptic";
    default:
      throw std::runtime_error("Unrecognized HapticOutput.");
  }
}

constexpr XrPosef translatePose(const Pose& pose) {
  auto [px, py, pz] = pose.position;
  auto [ox, oy, oz, ow] = pose.orientation;
  return XrPosef{
    .orientation = {ox, oy, oz, ow},
      .position = {px, py, pz}
  };
}

constexpr Pose translateXrPosef(const XrPosef& pose) {
  auto [px, py, pz] = pose.position;
  auto [ox, oy, oz, ow] = pose.orientation;
  return Pose{
    .position = {px, py, pz},
      .orientation = {ox, oy, oz, ow}
  };
}

}  // namespace xr::openxr
