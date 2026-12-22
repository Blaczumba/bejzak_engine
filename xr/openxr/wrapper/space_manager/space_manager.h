#pragma once

#include "common/ref/ref.h"
#include "common/ref/ref_traits.h"
#include "common/ref/reference_counter_with_metadata.h"
#include "xr/openxr/wrapper/session/session.h"
#include "xr/openxr/wrapper/space/space.h"
#include "xr/openxr/wrapper/util/ref.h"
#include "xr/space_manager.h"
#include "xr/types.h"

namespace xr::openxr {

class SpaceManager : public xr::SpaceManager {
public:
  SpaceManager(const Session& session);

  common::Ref<common::RefType::XrSpace> createReferenceSpace(
      ReferenceSpaceType type, const Pose& pose) override;

  common::Ref<common::RefType::XrSpace> createActionSpace(
      common::Ref<common::RefType::XrAction>& action, const Pose& pose) override;

  void destroySpace(common::Ref<common::RefType::XrSpace>& space) override;

private:
  const Session& _session;

  common::ReferenceCounterWithMetadata<Space> _spacePool;
};

}  // namespace xr::openxr
