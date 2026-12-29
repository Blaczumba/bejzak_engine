#pragma once

#include <openxr/openxr.h>
#include <stdexcept>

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
