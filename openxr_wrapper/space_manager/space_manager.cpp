#include "openxr_wrapper/space_manager/space_manager.h"

#include <openxr/openxr.h>

#include "openxr_wrapper/space/space.h"
#include "openxr_wrapper/util/adapter.h"

namespace xrw {

SpaceManager::SpaceManager(const Session& session) : _session(session) {}

common::Ref<common::RefType::XrSpace> SpaceManager::createReferenceSpace(
    xr::ReferenceSpaceType type, const xr::Pose& pose) {
  auto [space, metadata] =
      ReferenceSpaceBuilder()
          .withType(translateReferenceType(type))
          .withPose(translatePose(pose))
          .buildWithMetadata(_session.getXrSession());
  return _spacePool.transferResource(std::move(space), std::move(metadata)).value();
}

common::Ref<common::RefType::XrSpace> SpaceManager::createActionSpace(
    common::Ref<common::RefType::XrAction>& action, const xr::Pose& pose) {
  auto [space, metadata] =
      ActionSpaceBuilder()
          .withAction(common::WeakResourceRef<Action>(action)->getXrResource())
          .withPose(translatePose(pose))
          .buildWithMetadata(_session.getXrSession());
  return _spacePool.transferResource(std::move(space), std::move(metadata)).value();
}

void SpaceManager::destroySpace(common::Ref<common::RefType::XrSpace>& space) {}

}  // namespace xrw
