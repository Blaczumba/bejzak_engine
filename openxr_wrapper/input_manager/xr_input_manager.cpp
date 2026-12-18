#include "openxr_wrapper/input_manager/xr_input_manager.h"

#include "openxr_wrapper/util/check.h"

namespace xrw {
namespace {

constexpr XrActionType translatePlatformXrActionType(platform::XrActionType type) {
  switch (type) {
    case platform::XrActionType::BOOLEAN:
      return XR_ACTION_TYPE_BOOLEAN_INPUT;
    case platform::XrActionType::FLOAT:
      return XR_ACTION_TYPE_FLOAT_INPUT;
    case platform::XrActionType::VECTOR2D:
      return XR_ACTION_TYPE_VECTOR2F_INPUT;
    case platform::XrActionType::POSE:
      return XR_ACTION_TYPE_POSE_INPUT;
    case platform::XrActionType::HAPTIC:
      return XR_ACTION_TYPE_VIBRATION_OUTPUT;
    default:
      throw std::runtime_error("Unrecognized platform::XrActionType.");
  }
}

}  // namespace

XrInputManager::XrInputManager(const Core& core, const EventsManager& sessionManager)
	: _core(core), _sessionManager(sessionManager) {}

common::Ref<common::RefType::XrAction> XrInputManager::createAction(
    common::Ref<common::RefType::XrActionSet> actionSet, platform::XrActionType type,
    std::string_view name, std::string_view localizedName) override {
  auto [action, metadata] =
      ActionBuilder()
          .withType(translatePlatformXrActionType(type))
          .withName(name)
          .withLocalizedName(localizedName)
          .buildWithMetadata(WeakRef<ActionSet>(actionSet).getXrResource());
  return _actionPool.transferResource(std::move(action), std::move(metadata));
}

common::Ref<common::RefType::XrActionSet> XrInputManager::createActionSet(
    std::string_view name, std::string_view localizedName) override {
  auto [actionSet, metadata] =
      ActionSetBuilder()
          .withName(name)
          .withLocalizedName(localizedName)
          .buildWithMetadata(_core.getXrInstance());
  return _actionSetPool.transferResource(std::move(actionSet), std::move(metadata));
}

}  // namespace xrw
