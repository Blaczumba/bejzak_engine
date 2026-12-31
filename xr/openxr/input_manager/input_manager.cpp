#include "xr/openxr/input_manager/input_manager.h"

#include <cassert>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <initializer_list>
#include <openxr/openxr.h>
#include <ranges>
#include <ryml.hpp>
#include <span>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <variant>

#include "common/ref/ref.h"
#include "common/ref/ref_traits.h"
#include "lib/buffer/buffer.h"
#include "platform/file_loader/file_loader.h"
#include "xr/action.h"
#include "xr/input_manager.h"
#include "xr/openxr/core/core.h"
#include "xr/openxr/platform/events_manager.h"
#include "xr/openxr/util/adapter.h"
#include "xr/openxr/util/check.h"
#include "xr/openxr/util/ref.h"
#include "xr/openxr/wrapper/action/action.h"
#include "xr/openxr/wrapper/space/space.h"
#include "xr/types.h"

namespace xr::openxr {
namespace {

constexpr XrActionType translatePlatformXrActionType(ActionType type) {
  switch (type) {
    case ActionType::BOOLEAN:
      return XR_ACTION_TYPE_BOOLEAN_INPUT;
    case ActionType::FLOAT:
      return XR_ACTION_TYPE_FLOAT_INPUT;
    case ActionType::VECTOR2D:
      return XR_ACTION_TYPE_VECTOR2F_INPUT;
    case ActionType::POSE:
      return XR_ACTION_TYPE_POSE_INPUT;
    case ActionType::HAPTIC:
      return XR_ACTION_TYPE_VIBRATION_OUTPUT;
    default:
      throw std::runtime_error("Unrecognized platform::XrActionType.");
  }
}

ryml::Tree parseYamlInPlace(std::span<std::byte> yaml) {
  return ryml::parse_in_place(ryml::substr(reinterpret_cast<char*>(yaml.data()), yaml.size()));
}

}  // namespace

InputManager::InputManager(const Core& core, const EventsManager& sessionManager,
                           const platform::FileLoader& fileLoader)
  : _core(core), _sessionManager(sessionManager),
    _interactionProfilesBuffer(fileLoader.loadFileToBuffer(INTERACTION_PROFILES_PATH)),
    _interactionProfiles(parseYamlInPlace(_interactionProfilesBuffer)) {}

common::Ref<common::RefType::XrAction> InputManager::allocateAction(
    XrActionSet actionSet, XrActionType type, std::string_view name, std::string_view localizedName,
    std::initializer_list<SubactionPath> subactionPaths) {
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

xr::Action<Pose> InputManager::createActionPose(
    common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
    std::string_view localizedName, std::initializer_list<SubactionPath> subactionPaths) {
  return xr::Action<Pose>(
      allocateAction(WeakRef<ActionSet>(actionSet)->getActionSet(), XR_ACTION_TYPE_POSE_INPUT, name,
                     localizedName, subactionPaths));
}

xr::Action<bool> InputManager::createActionBoolean(
    common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
    std::string_view localizedName, std::initializer_list<SubactionPath> subactionPaths) {
  return xr::Action<bool>(
      allocateAction(WeakRef<ActionSet>(actionSet)->getActionSet(), XR_ACTION_TYPE_BOOLEAN_INPUT,
                     name, localizedName, subactionPaths));
}

xr::Action<float> InputManager::createActionFloat(
    common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
    std::string_view localizedName, std::initializer_list<SubactionPath> subactionPaths) {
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

std::expected<Pose, InputManager::Error> InputManager::getActionState(
    xr::Action<Pose>& action, common::Ref<common::RefType::XrSpace>& actionSpace,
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

std::expected<bool, InputManager::Error> InputManager::getActionState(xr::Action<bool>& action) {
  WeakRef<Action> actionView(action.getRef());
  assert(actionView.getMetadata().type == XR_ACTION_TYPE_BOOLEAN_INPUT
         && "XrAction has different type from XR_ACTION_TYPE_BOOLEAN_INPUT.");
  if (!_sessionManager.isSessionFocused()) {
    return std::unexpected(Error::SESSION_NOT_FOCUSED);
  }
  const XrActionStateGetInfo actionStateGetInfo{
    .type = XR_TYPE_ACTION_STATE_GET_INFO, .action = actionView.getXrResource()};
  XrActionStateBoolean actionState{.type = XR_TYPE_ACTION_STATE_BOOLEAN};
  CHECK_XRCMD(xrGetActionStateBoolean(
                  _sessionManager.getXrSession(), &actionStateGetInfo, &actionState),
              "Failed to get the boolean action state.");
  if (actionState.isActive == XR_FALSE) [[unlikely]] {
    return std::unexpected(Error::ACTION_INACTIVE);
  }
  return actionState.currentState == XR_TRUE;
}

std::expected<float, InputManager::Error> InputManager::getActionState(xr::Action<float>& action) {
  WeakRef<Action> actionView(action.getRef());
  assert(actionView.getMetadata().type == XR_ACTION_TYPE_FLOAT_INPUT
         && "XrAction has different type from XR_ACTION_TYPE_FLOAT_INPUT.");
  if (!_sessionManager.isSessionFocused()) {
    return std::unexpected(Error::SESSION_NOT_FOCUSED);
  }
  const XrActionStateGetInfo actionStateGetInfo{
    .type = XR_TYPE_ACTION_STATE_GET_INFO, .action = actionView.getXrResource()};
  XrActionStateFloat actionState{.type = XR_TYPE_ACTION_STATE_FLOAT};
  CHECK_XRCMD(
      xrGetActionStateFloat(_sessionManager.getXrSession(), &actionStateGetInfo, &actionState),
      "Failed to get the float action state.");
  if (actionState.isActive == XR_FALSE) [[unlikely]] {
    return std::unexpected(Error::ACTION_INACTIVE);
  }
  return actionState.currentState;
}

std::expected<ActionState, InputManager::Error> InputManager::getActionState(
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

}  // namespace xr::openxr
