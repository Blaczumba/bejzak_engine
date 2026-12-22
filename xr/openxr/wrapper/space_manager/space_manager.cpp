#include "xr/openxr/wrapper/space_manager/space_manager.h"

#include <utility>

#include "common/ref/ref.h"
#include "common/ref/ref_traits.h"
#include "xr/openxr/wrapper/session/session.h"
#include "xr/openxr/wrapper/space/space.h"
#include "xr/openxr/wrapper/util/adapter.h"
#include "xr/types.h"

namespace xr::openxr {

SpaceManager::SpaceManager(const Session& session) : _session(session) {}

common::Ref<common::RefType::XrSpace> SpaceManager::createReferenceSpace(
    ReferenceSpaceType type, const Pose& pose) {
  auto [space, metadata] =
      ReferenceSpaceBuilder()
          .withType(translateReferenceType(type))
          .withPose(translatePose(pose))
          .buildWithMetadata(_session.getXrSession());
  return _spacePool.transferResource(std::move(space), std::move(metadata)).value();
}

common::Ref<common::RefType::XrSpace> SpaceManager::createActionSpace(
    common::Ref<common::RefType::XrAction>& action, const Pose& pose) {
  auto [space, metadata] =
      ActionSpaceBuilder()
          .withAction(common::WeakResourceRef<Action>(action)->getXrResource())
          .withPose(translatePose(pose))
          .buildWithMetadata(_session.getXrSession());
  return _spacePool.transferResource(std::move(space), std::move(metadata)).value();
}

void SpaceManager::destroySpace(common::Ref<common::RefType::XrSpace>& space) {}

}  // namespace xr::openxr
