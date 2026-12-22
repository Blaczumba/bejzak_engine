#pragma once

#include <memory>
#include <openxr/openxr.h>
#include <tuple>
#include <variant>

namespace xr::openxr {

class Space {
  Space(XrSpace space);

public:
  Space() noexcept = default;

  static Space createReferenceSpace(
      XrSession session, const XrReferenceSpaceCreateInfo& createInfo);

  static std::unique_ptr<Space> create(XrSession session, XrReferenceSpaceType type);

  static Space createActionSpace(XrSession session, const XrActionSpaceCreateInfo& createInfo);

  static std::unique_ptr<Space> create(
      XrSession session, XrAction action, XrPosef poseInActionSpace, XrPath subactionPath = 0);

  ~Space();

  XrSpace getXrSpace() const noexcept;

  XrSpace getXrResource() const noexcept;

private:
  XrSpace _space = XR_NULL_HANDLE;
};

struct ReferenceSpaceMetadata {
  XrReferenceSpaceType type;
  XrPosef poseInReferenceSpace;
};

struct ActionSpaceMetadata {
  XrAction action;
  XrPath subactionPath;
  XrPosef poseInActionSpace;
};

using SpaceMetadata = std::variant<ReferenceSpaceMetadata, ActionSpaceMetadata>;

class ReferenceSpaceBuilder {
public:
  ReferenceSpaceBuilder() noexcept = default;

  ~ReferenceSpaceBuilder() = default;

  ReferenceSpaceBuilder&& withType(XrReferenceSpaceType type) &&;

  ReferenceSpaceBuilder&& withPose(const XrPosef& pose) &&;

  Space build(XrSession session) const&&;

  std::tuple<Space, ReferenceSpaceMetadata> buildWithMetadata(XrSession session) const&&;

private:
  XrReferenceSpaceCreateInfo _createInfo{.type = XR_TYPE_REFERENCE_SPACE_CREATE_INFO,
                                         .referenceSpaceType = XR_REFERENCE_SPACE_TYPE_LOCAL};
};

class ActionSpaceBuilder {
public:
  ActionSpaceBuilder() noexcept = default;

  ~ActionSpaceBuilder() = default;

  ActionSpaceBuilder&& withAction(XrAction action) &&;

  ActionSpaceBuilder&& withSubactionPath(XrPath path) &&;

  ActionSpaceBuilder&& withPose(const XrPosef& pose) &&;

  Space build(XrSession session) const&&;

  std::tuple<Space, ActionSpaceMetadata> buildWithMetadata(XrSession session) const&&;

private:
  XrActionSpaceCreateInfo _createInfo{XR_TYPE_ACTION_SPACE_CREATE_INFO};
};

}  // namespace xr::openxr
