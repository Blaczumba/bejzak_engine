#include "openxr_wrapper/input_manager/input_manager.h"

#include <ranges>

#include "lib/buffer/buffer.h"
#include "openxr_wrapper/util/adapter.h"
#include "openxr_wrapper/util/check.h"

namespace xrw {
namespace {

constexpr XrActionType translatePlatformXrActionType(xr::ActionType type) {
  switch (type) {
    case xr::ActionType::BOOLEAN:
      return XR_ACTION_TYPE_BOOLEAN_INPUT;
    case xr::ActionType::FLOAT:
      return XR_ACTION_TYPE_FLOAT_INPUT;
    case xr::ActionType::VECTOR2D:
      return XR_ACTION_TYPE_VECTOR2F_INPUT;
    case xr::ActionType::POSE:
      return XR_ACTION_TYPE_POSE_INPUT;
    case xr::ActionType::HAPTIC:
      return XR_ACTION_TYPE_VIBRATION_OUTPUT;
    default:
      throw std::runtime_error("Unrecognized platform::XrActionType.");
  }
}

}  // namespace

InputManager::InputManager(const Core& core, const EventsManager& sessionManager)
  : _core(core), _sessionManager(sessionManager) {}

common::Ref<common::RefType::XrAction> InputManager::allocateAction(
    XrActionSet actionSet, XrActionType type, std::string_view name, std::string_view localizedName,
    std::initializer_list<xr::SubactionPath> subactionPaths) {
  lib::Buffer<XrPath> xrSubactionPaths(subactionPaths.size());
  for (auto&& [xrSubactionPath, subactionPath] :
       std::views::zip(xrSubactionPaths, subactionPaths)) {
    CHECK_XRCMD(xrStringToPath(
                    _core.getXrInstance(), translateSubactionPath(subactionPath), &xrSubactionPath),
                "Failed to get XrPath of the subaction path.");
  }

  auto [action, metadata] =
      ActionBuilder()
          .withType(type)
          .withName(name)
          .withLocalizedName(localizedName)
          .withSubactionPaths(xrSubactionPaths)
          .buildWithMetadata(actionSet);
  // TODO: If returned error then we should allocate new pool.
  return _actionPool.transferResource(std::move(action), std::move(metadata)).value();
}

xr::Action<xr::Pose> InputManager::createActionPose(
    common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
    std::string_view localizedName, std::initializer_list<xr::SubactionPath> subactionPaths) {
  return xr::Action<xr::Pose>(
      allocateAction(WeakRef<ActionSet>(actionSet)->getActionSet(), XR_ACTION_TYPE_POSE_INPUT, name,
                     localizedName, subactionPaths));
}

xr::Action<bool> InputManager::createActionBoolean(
    common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
    std::string_view localizedName, std::initializer_list<xr::SubactionPath> subactionPaths) {
  return xr::Action<bool>(
      allocateAction(WeakRef<ActionSet>(actionSet)->getActionSet(), XR_ACTION_TYPE_BOOLEAN_INPUT,
                     name, localizedName, subactionPaths));
}

xr::Action<float> InputManager::createActionFloat(
    common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
    std::string_view localizedName, std::initializer_list<xr::SubactionPath> subactionPaths) {
  return xr::Action<float>(
      allocateAction(WeakRef<ActionSet>(actionSet)->getActionSet(), XR_ACTION_TYPE_FLOAT_INPUT,
                     name, localizedName, subactionPaths));
}

common::Ref<common::RefType::XrActionSet> InputManager::createActionSet(
    std::string_view name, std::string_view localizedName) {
  auto [actionSet, metadata] =
      ActionSetBuilder()
          .withName(name)
          .withLocalizedName(localizedName)
          .buildWithMetadata(_core.getXrInstance());
  _allocatedActionSets.push_back(actionSet.getActionSet());
  // TODO: If returned error then we should allocate new pool.
  return _actionSetPool.transferResource(std::move(actionSet), std::move(metadata)).value();
}

void InputManager::activateActionSet(common::Ref<common::RefType::XrActionSet>& actionSet) {
  _activeActionSets.push_back(XrActiveActionSet{
    .actionSet = WeakRef<ActionSet>(actionSet)->getActionSet(), .subactionPath = XR_NULL_PATH});
}

void InputManager::deactivateActionSet(common::Ref<common::RefType::XrActionSet>& actionSet) {
  std::erase_if(_activeActionSets, [xrActionSet = WeakRef<ActionSet>(actionSet).getXrResource()](
                                       const XrActiveActionSet& activeActionSet) {
    return activeActionSet.actionSet == xrActionSet;
  });
}

std::expected<xr::Pose, InputManager::Error> InputManager::getActionState(
    xr::Action<xr::Pose>& action, common::Ref<common::RefType::XrSpace>& actionSpace,
    common::Ref<common::RefType::XrSpace>& baseSpace) {
  WeakRef<Action> actionView(action.getRef());
  WeakRef<Space> actionSpaceView(actionSpace);
  WeakRef<Space> baseSpaceView(baseSpace);
  assert(actionView.getMetadata().type == XR_ACTION_TYPE_POSE_INPUT
         && "XrAction has different type from XR_ACTION_TYPE_POSE_INPUT.");
  assert(std::holds_alternative<ActionSpaceMetadata>(actionSpaceView.getMetadata())
         && "The given space is not and Action Space.");
  assert(actionView.getXrResource()
             == std::get<ActionSpaceMetadata>(actionSpaceView.getMetadata()).action
         && "Given action space is not related to the action.");
  if (!_sessionManager.isSessionFocused()) {
    return std::unexpected(Error::SESSION_NOT_FOCUSED);
  }
  const XrActionStateGetInfo actionStateGetInfo{
    .type = XR_TYPE_ACTION_STATE_GET_INFO, .action = actionView.getXrResource()};
  XrActionStatePose actionStatePose;
  xrGetActionStatePose(_sessionManager.getXrSession(), &actionStateGetInfo, &actionStatePose);
  if (actionStatePose.isActive == XR_FALSE) [[unlikely]] {
    return std::unexpected(Error::ACTION_INACTIVE);
  }

  //  XrSpaceLocation spaceLocation{XR_TYPE_SPACE_LOCATION};
  //  XrResult result = xrLocateSpace(
  //      actionSpaceView.getXrResource(), baseSpaceView.getXrResource(),
  //      context.predictedDisplayTime, &spaceLocation);
  //  if ((spaceLocation.locationFlags & XR_VIEW_STATE_POSITION_VALID_BIT) == 0) [[unlikely]] {
  //    return std::unexpected(Error::POSITION_INVALID);
  //  }
  //  if ((spaceLocation.locationFlags & XR_VIEW_STATE_ORIENTATION_VALID_BIT) == 0) [[unlikely]] {
  //    return std::unexpected(Error::ORIENTATION_INVALID);
  //  }
  //  return translateXrPosef(spaceLocation.pose);
}

std::expected<xr::ActionState, InputManager::Error> InputManager::getActionState(
    common::Ref<common::RefType::XrAction>& action) {
  return {};
}

void InputManager::attachActionSetsToSession() {
  const XrSessionActionSetsAttachInfo attachInfo{
    .type = XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO,
    .countActionSets = static_cast<uint32_t>(_allocatedActionSets.size()),
    .actionSets = _allocatedActionSets.data()};
  CHECK_XRCMD(xrAttachSessionActionSets(_sessionManager.getXrSession(), &attachInfo),
              "Failed to attach action sets.");
  _allocatedActionSets = {};
}

void InputManager::pollInputEventsAndActions() {
  if (!_sessionManager.isSessionFocused()) {
    return;
  }
  const XrActionsSyncInfo syncInfo{
    .type = XR_TYPE_ACTIONS_SYNC_INFO,
    .countActiveActionSets = static_cast<uint32_t>(_activeActionSets.size()),
    .activeActionSets = _activeActionSets.data()};
  CHECK_XRCMD(xrSyncActions(_sessionManager.getXrSession(), &syncInfo), "Failed to sync actions.");
}

}  // namespace xrw
