#pragma once

#include <openxr/openxr.h>
#include <string_view>

#include "openxr_wrapper/util/check.h"
#include "xr/types.h"

namespace xrw {

constexpr XrReferenceSpaceType translateReferenceType(xr::ReferenceSpaceType type) {
  switch (type) {
    case xr::ReferenceSpaceType::LOCAL:
      return XR_REFERENCE_SPACE_TYPE_LOCAL;
    case xr::ReferenceSpaceType::VIEW:
      return XR_REFERENCE_SPACE_TYPE_VIEW;
    case xr::ReferenceSpaceType::STAGE:
      return XR_REFERENCE_SPACE_TYPE_STAGE;
    default:
      throw std::runtime_error("Unrecognized ReferenceSpaceType.");
  }
}

constexpr const char* translateSubactionPath(xr::SubactionPath subactionPath) {
  switch (subactionPath) {
    case xr::SubactionPath::HEAD:
      return "/user/head";
    case xr::SubactionPath::HAND_LEFT:
      return "/user/hand/left";
    case xr::SubactionPath::HAND_RIGHT:
      return "/user/hand/right";
    case xr::SubactionPath::GAMEPAD:
      return "/user/gamepad";
    default:
      throw std::runtime_error("Unrecognized SubactionPath.");
  }
}

constexpr XrPosef translatePose(const xr::Pose& pose) {
  auto [px, py, pz] = pose.position;
  auto [ox, oy, oz, ow] = pose.orientation;
  return XrPosef{
    .orientation = {ox, oy, oz, ow},
      .position = {px, py, pz}
  };
}

constexpr xr::Pose translateXrPosef(const XrPosef& pose) {
  auto [px, py, pz] = pose.position;
  auto [ox, oy, oz, ow] = pose.orientation;
  return xr::Pose{
    .position = {px, py, pz},
      .orientation = {ox, oy, oz, ow}
  };
}

}  // namespace xrw
