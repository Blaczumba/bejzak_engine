#pragma once

#include "common/ref/ref.h"
#include "common/ref/ref_traits.h"
#include "xr/types.h"

namespace xr {

class SpaceManager {
public:
  virtual common::Ref<common::RefType::XrSpace> createReferenceSpace(
      ReferenceSpaceType type, const Pose& pose) = 0;

  virtual common::Ref<common::RefType::XrSpace> createActionSpace(
      common::Ref<common::RefType::XrAction>& action, const Pose& pose) = 0;

  virtual void destroySpace(common::Ref<common::RefType::XrSpace>& space) = 0;
};

}  // namespace xr
