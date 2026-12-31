#include "xr/openxr/input_manager/input_manager.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <expected>
#include <format>
#include <initializer_list>
#include <memory>
#include <openxr/openxr.h>
#include <ranges>
#include <ryml.hpp>
#include <span>
#include <spdlog/spdlog.h>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

#include "common/ref/ref.h"
#include "common/ref/ref_traits.h"
#include "lib/buffer/buffer.h"
#include "lib/file/file.h"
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

std::string_view toStringView(ryml::csubstr text) {
  return std::string_view(text.data(), text.size());
}

XrPath getXrPath(XrInstance instance, std::string_view path) {
  std::array<char, XR_MAX_PATH_LENGTH> buffer;
  lib::file::joinPathsInto(buffer, path);
  XrPath xrPath;
  CHECK_XRCMD(xrStringToPath(instance, buffer.data(), &xrPath), "Failed to get XrPath.");
  return xrPath;
}

bool isFullPath(std::string_view path) {
  return path.starts_with("/user/");
}

// Path which starts with the user path is already full. Otherwise it is a component path shared by
// all the user paths of the interaction profile. The path is valid only during the function call.
template <typename Function>
void forEachFullPath(ryml::ConstNodeRef profile, ryml::ConstNodeRef binding, Function&& function) {
  const std::string_view path = toStringView(binding.at("path").val());
  if (isFullPath(path)) {
    function(path);
    return;
  }
  std::array<char, XR_MAX_PATH_LENGTH> buffer;
  for (ryml::ConstNodeRef userPath : profile.at("user_paths").children()) {
    const size_t size = lib::file::joinPathsInto(buffer, toStringView(userPath.val()), path);
    function(std::string_view(buffer.data(), size));
  }
}

bool belongsToSubactionPath(std::string_view path, SubactionPath subactionPath) {
  const std::string_view userPath = translateSubactionPath(subactionPath);
  return path.starts_with(userPath) && path.substr(userPath.size()).starts_with('/');
}

bool hasUserPath(ryml::ConstNodeRef profile, SubactionPath subactionPath) {
  for (ryml::ConstNodeRef userPath : profile.at("user_paths").children()) {
    if (toStringView(userPath.val()) == translateSubactionPath(subactionPath)) {
      return true;
    }
  }
  return false;
}

bool hasBinding(ryml::ConstNodeRef profile, std::string_view input, SubactionPath subactionPath) {
  for (ryml::ConstNodeRef binding : profile.at("bindings").children()) {
    if (toStringView(binding.at("input").val()) != input) {
      continue;
    }
    const std::string_view path = toStringView(binding.at("path").val());
    if (isFullPath(path) ? belongsToSubactionPath(path, subactionPath) :
                           hasUserPath(profile, subactionPath)) {
      return true;
    }
  }
  return false;
}

bool isAvailable(const Core& core, ryml::ConstNodeRef node) {
  return !node.has_child("extension")
         || core.isExtensionEnabled(toStringView(node.at("extension").val()));
}

}  // namespace

InputManager::Setup::Setup(const platform::FileLoader& fileLoader)
  : interactionProfilesBuffer(fileLoader.loadFileToBuffer(INTERACTION_PROFILES_PATH)),
    interactionProfiles(parseYamlInPlace(interactionProfilesBuffer)) {}

InputManager::InputManager(
    const Core& core, const EventsManager& sessionManager, const platform::FileLoader& fileLoader)
  : _core(core), _sessionManager(sessionManager), _setup(std::make_unique<Setup>(fileLoader)) {}

common::Ref<common::RefType::XrAction> InputManager::allocateAction(
    common::Ref<common::RefType::XrActionSet>& actionSet, XrActionType type, std::string_view input,
    std::string_view name, std::string_view localizedName,
    std::initializer_list<SubactionPath> subactionPaths) {
  assert(_setup != nullptr
         && "Actions cannot be created after the action sets have been attached to the session.");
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
          .buildWithMetadata(WeakRef<ActionSet>(actionSet)->getActionSet());
  addSuggestedBindings(action.getAction(), input, subactionPaths);
  // TODO: If returned error then we should allocate new pool.
  return _actionPool.transferResource(std::move(action), std::move(metadata)).value();
}

void InputManager::addSuggestedBindings(
    XrAction action, std::string_view input, std::initializer_list<SubactionPath> subactionPaths) {
  bool isDeclared = false;
  bool isBound = false;
  for (ryml::ConstNodeRef profile :
       _setup->interactionProfiles.crootref().at("profiles").children()) {
    const std::string_view interactionProfile = toStringView(profile.at("path").val());
    const XrPath xrInteractionProfile = getXrPath(_core.getXrInstance(), interactionProfile);
    const bool isProfileAvailable = isAvailable(_core, profile);
    for (ryml::ConstNodeRef binding : profile.at("bindings").children()) {
      if (toStringView(binding.at("input").val()) != input) {
        continue;
      }
      const bool isBindingAvailable = isProfileAvailable && isAvailable(_core, binding);
      forEachFullPath(profile, binding, [&](std::string_view path) {
        if (!std::empty(subactionPaths)
            && std::ranges::none_of(subactionPaths, [path](SubactionPath subactionPath) {
                 return belongsToSubactionPath(path, subactionPath);
               })) {
          return;
        }
        isDeclared = true;
        if (isBindingAvailable) {
          addSuggestedBinding(action, xrInteractionProfile, getXrPath(_core.getXrInstance(), path));
          isBound = true;
        }
      });
    }

    // Only one interaction profile is active per user path, so the other ones do not fill the gap.
    for (SubactionPath subactionPath : subactionPaths) {
      if (isProfileAvailable && hasUserPath(profile, subactionPath)
          && !hasBinding(profile, input, subactionPath)) {
        spdlog::info("Input {} has no binding for {} in {}.", input,
                     translateSubactionPath(subactionPath), interactionProfile);
      }
    }
  }
  if (!isDeclared) {
    throw std::runtime_error(std::format(
        "Input {} has no binding for the requested user paths in any interaction profile.", input));
  }
  if (!isBound) {
    spdlog::warn(
        "Input {} is not bound, because the required OpenXR extension is not enabled.", input);
  }
}

void InputManager::addSuggestedBinding(XrAction action, XrPath interactionProfile, XrPath path) {
  std::vector<InteractionProfileBindings>& suggestedBindings = _setup->suggestedBindings;
  auto it = std::ranges::find(
      suggestedBindings, interactionProfile, &InteractionProfileBindings::interactionProfile);
  if (it == suggestedBindings.end()) {
    it = suggestedBindings.insert(it, InteractionProfileBindings{interactionProfile, {}});
  }
  it->bindings.push_back(XrActionSuggestedBinding{.action = action, .binding = path});
}

xr::Action<Pose> InputManager::createAction(
    common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
    std::string_view localizedName, PoseInput input,
    std::initializer_list<SubactionPath> subactionPaths) {
  return allocateAction(actionSet, XR_ACTION_TYPE_POSE_INPUT, translateInput(input), name,
                        localizedName, subactionPaths);
}

xr::Action<bool> InputManager::createAction(
    common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
    std::string_view localizedName, BooleanInput input,
    std::initializer_list<SubactionPath> subactionPaths) {
  return allocateAction(actionSet, XR_ACTION_TYPE_BOOLEAN_INPUT, translateInput(input), name,
                        localizedName, subactionPaths);
}

xr::Action<float> InputManager::createAction(
    common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
    std::string_view localizedName, FloatInput input,
    std::initializer_list<SubactionPath> subactionPaths) {
  return allocateAction(actionSet, XR_ACTION_TYPE_FLOAT_INPUT, translateInput(input), name,
                        localizedName, subactionPaths);
}

xr::Action<Vector2d> InputManager::createAction(
    common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
    std::string_view localizedName, Vector2dInput input,
    std::initializer_list<SubactionPath> subactionPaths) {
  return allocateAction(actionSet, XR_ACTION_TYPE_VECTOR2F_INPUT, translateInput(input), name,
                        localizedName, subactionPaths);
}

xr::Action<Haptic> InputManager::createAction(
    common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
    std::string_view localizedName, HapticOutput output,
    std::initializer_list<SubactionPath> subactionPaths) {
  return allocateAction(actionSet, XR_ACTION_TYPE_VIBRATION_OUTPUT, translateInput(output), name,
                        localizedName, subactionPaths);
}

common::Ref<common::RefType::XrActionSet> InputManager::createActionSet(
    std::string_view name, std::string_view localizedName) {
  assert(_setup != nullptr
         && "Action sets cannot be created after others have been attached to the session.");
  auto [actionSet, metadata] =
      ActionSetBuilder()
          .withName(name)
          .withLocalizedName(localizedName)
          .buildWithMetadata(_core.getXrInstance());
  _setup->actionSets.push_back(actionSet.getActionSet());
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
    common::Ref<common::RefType::XrSpace>& baseSpace, int64_t predictedDisplayTime) {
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
  XrActionStatePose actionStatePose{.type = XR_TYPE_ACTION_STATE_POSE};
  CHECK_XRCMD(xrGetActionStatePose(
                  _sessionManager.getXrSession(), &actionStateGetInfo, &actionStatePose),
              "Failed to get the pose action state.");
  if (actionStatePose.isActive == XR_FALSE) [[unlikely]] {
    return std::unexpected(Error::ACTION_INACTIVE);
  }

  XrSpaceLocation spaceLocation{.type = XR_TYPE_SPACE_LOCATION};
  CHECK_XRCMD(xrLocateSpace(actionSpaceView.getXrResource(), baseSpaceView.getXrResource(),
                            predictedDisplayTime, &spaceLocation),
              "Failed to locate the action space.");
  if ((spaceLocation.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT) == 0) [[unlikely]] {
    return std::unexpected(Error::POSITION_INVALID);
  }
  if ((spaceLocation.locationFlags & XR_SPACE_LOCATION_ORIENTATION_VALID_BIT) == 0) [[unlikely]] {
    return std::unexpected(Error::ORIENTATION_INVALID);
  }
  return translateXrPosef(spaceLocation.pose);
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

std::expected<Vector2d, InputManager::Error> InputManager::getActionState(
    xr::Action<Vector2d>& action) {
  WeakRef<Action> actionView(action.getRef());
  assert(actionView.getMetadata().type == XR_ACTION_TYPE_VECTOR2F_INPUT
         && "XrAction has different type from XR_ACTION_TYPE_VECTOR2F_INPUT.");
  if (!_sessionManager.isSessionFocused()) {
    return std::unexpected(Error::SESSION_NOT_FOCUSED);
  }
  const XrActionStateGetInfo actionStateGetInfo{
    .type = XR_TYPE_ACTION_STATE_GET_INFO, .action = actionView.getXrResource()};
  XrActionStateVector2f actionState{.type = XR_TYPE_ACTION_STATE_VECTOR2F};
  CHECK_XRCMD(
      xrGetActionStateVector2f(_sessionManager.getXrSession(), &actionStateGetInfo, &actionState),
      "Failed to get the vector2d action state.");
  if (actionState.isActive == XR_FALSE) [[unlikely]] {
    return std::unexpected(Error::ACTION_INACTIVE);
  }
  return Vector2d(actionState.currentState.x, actionState.currentState.y);
}

void InputManager::attachActionSetsToSession() {
  assert(_setup != nullptr && "Action sets can be attached to the session only once.");
  for (const InteractionProfileBindings& profile : _setup->suggestedBindings) {
    const XrInteractionProfileSuggestedBinding suggestedBinding{
      .type = XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING,
      .interactionProfile = profile.interactionProfile,
      .countSuggestedBindings = static_cast<uint32_t>(profile.bindings.size()),
      .suggestedBindings = profile.bindings.data()};
    CHECK_XRCMD(xrSuggestInteractionProfileBindings(_core.getXrInstance(), &suggestedBinding),
                "Failed to suggest the interaction profile bindings.");
  }

  const XrSessionActionSetsAttachInfo attachInfo{
    .type = XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO,
    .countActionSets = static_cast<uint32_t>(_setup->actionSets.size()),
    .actionSets = _setup->actionSets.data()};
  CHECK_XRCMD(xrAttachSessionActionSets(_sessionManager.getXrSession(), &attachInfo),
              "Failed to attach action sets.");

  _setup.reset();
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
