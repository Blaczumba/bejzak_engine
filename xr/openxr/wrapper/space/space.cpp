#include "space.h"

#include <cassert>
#include <memory>
#include <openxr/openxr.h>
#include <tuple>
#include <utility>

#include "common/util/engine_exception.h"
#include "xr/openxr/wrapper/util/check.h"

namespace xr::openxr {

Space::Space(XrSpace space) : _space(space) {}

Space Space::createReferenceSpace(XrSession session, const XrReferenceSpaceCreateInfo& createInfo) {
  XrSpace space;
  CHECK_XRCMD(xrCreateReferenceSpace(session, &createInfo, &space), "Failed to create XrSpace.");
  return Space(space);
}

std::unique_ptr<Space> Space::create(XrSession session, XrReferenceSpaceType type) {
  if (session == XR_NULL_HANDLE) [[unlikely]] {
    throw EngineException("Cannot create XrSpace from XR_NULL_HANDLE XrSession.");
  }
  const XrReferenceSpaceCreateInfo referenceSpaceCreateInfo = {
    .type = XR_TYPE_REFERENCE_SPACE_CREATE_INFO,
    .referenceSpaceType = type,
    .poseInReferenceSpace = {
                             .orientation = {0.0f, 0.0f, 0.0f, 1.0f}, .position = {0.0f, 0.0f, 0.0f}}
  };
  XrSpace space;
  CHECK_XRCMD(xrCreateReferenceSpace(session, &referenceSpaceCreateInfo, &space),
              "Failed to create XrSpace.");
  return std::unique_ptr<Space>(new Space(space));
}

Space Space::createActionSpace(XrSession session, const XrActionSpaceCreateInfo& createInfo) {
  XrSpace space;
  CHECK_XRCMD(xrCreateActionSpace(session, &createInfo, &space), "Failed to create XrSpace.");
  return Space(space);
}

std::unique_ptr<Space> Space::create(
    XrSession session, XrAction action, XrPosef poseInActionSpace, XrPath subactionPath) {
  if (session == XR_NULL_HANDLE) [[unlikely]] {
    throw EngineException("Cannot create XrSpace from XR_NULL_HANDLE XrSession.");
  }
  const XrActionSpaceCreateInfo createInfo{
    .type = XR_TYPE_ACTION_SPACE_CREATE_INFO,
    .action = action,
    .subactionPath = subactionPath,
    .poseInActionSpace = poseInActionSpace};
  XrSpace space;
  CHECK_XRCMD(xrCreateActionSpace(session, &createInfo, &space), "Failed to create XrSpace.");
  return std::unique_ptr<Space>(new Space(space));
}

Space::~Space() {
  if (_space != XR_NULL_HANDLE) {
    xrDestroySpace(_space);
  }
}

XrSpace Space::getXrSpace() const noexcept {
  return _space;
}

XrSpace Space::getXrResource() const noexcept {
  return _space;
};

ReferenceSpaceBuilder&& ReferenceSpaceBuilder::withType(XrReferenceSpaceType type) && {
  _createInfo.referenceSpaceType = type;
  return std::move(*this);
}

ReferenceSpaceBuilder&& ReferenceSpaceBuilder::withPose(const XrPosef& pose) && {
  _createInfo.poseInReferenceSpace = pose;
  return std::move(*this);
}

Space ReferenceSpaceBuilder::build(XrSession session) const&& {
  return Space::createReferenceSpace(session, _createInfo);
}

std::tuple<Space, ReferenceSpaceMetadata> ReferenceSpaceBuilder::buildWithMetadata(
    XrSession session) const&& {
  return {
    Space::createReferenceSpace(session, _createInfo),
    ReferenceSpaceMetadata{.type = _createInfo.referenceSpaceType,
                           .poseInReferenceSpace = _createInfo.poseInReferenceSpace}
  };
}

ActionSpaceBuilder&& ActionSpaceBuilder::withAction(XrAction action) && {
  assert(action != XR_NULL_HANDLE && "XrAction cannot be XR_NULL_HANDLE.");
  _createInfo.action = action;
  return std::move(*this);
}

ActionSpaceBuilder&& ActionSpaceBuilder::withSubactionPath(XrPath path) && {
  assert(path != XR_NULL_PATH && "XrPath cannot be XR_NULL_PATH");
  _createInfo.subactionPath = path;
  return std::move(*this);
}

ActionSpaceBuilder&& ActionSpaceBuilder::withPose(const XrPosef& pose) && {
  _createInfo.poseInActionSpace = pose;
  return std::move(*this);
}

Space ActionSpaceBuilder::build(XrSession session) const&& {
  return Space::createActionSpace(session, _createInfo);
}

std::tuple<Space, ActionSpaceMetadata> ActionSpaceBuilder::buildWithMetadata(
    XrSession session) const&& {
  return {
    Space::createActionSpace(session, _createInfo),
    ActionSpaceMetadata{.action = _createInfo.action,
                        .subactionPath = _createInfo.subactionPath,
                        .poseInActionSpace = _createInfo.poseInActionSpace}
  };
}

}  // namespace xr::openxr
