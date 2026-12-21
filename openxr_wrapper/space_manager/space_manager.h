#pragma once

#include "common/ref/ref.h"
#include "common/ref/reference_counter_with_metadata.h"
#include "openxr_wrapper/session/session.h"
#include "openxr_wrapper/space/space.h"
#include "openxr_wrapper/util/ref.h"
#include "xr/space_manager.h"
#include "xr/types.h"

namespace xrw {

class SpaceManager : public xr::SpaceManager {
public:
  SpaceManager(const Session& session);

  common::Ref<common::RefType::XrSpace> createReferenceSpace(
      xr::ReferenceSpaceType type, const xr::Pose& pose) override;

  common::Ref<common::RefType::XrSpace> createActionSpace(
      common::Ref<common::RefType::XrAction>& action, const xr::Pose& pose) override;

  void destroySpace(common::Ref<common::RefType::XrSpace>& space) override;

private:
  const Session& _session;

  common::ReferenceCounterWithMetadata<Space> _spacePool;
};

}  // namespace xrw
