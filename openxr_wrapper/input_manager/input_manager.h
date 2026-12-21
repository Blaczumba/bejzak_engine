#pragma once

#include <initializer_list>
#include <string_view>
#include <vector>

#include "common/ref/reference_counter_with_metadata.h"
#include "openxr_wrapper/action/action_set.h"
#include "openxr_wrapper/core/core.h"
#include "openxr_wrapper/platform/events_manager.h"
#include "openxr_wrapper/util/ref.h"
#include "platform/input_manager/input_poller.h"
#include "xr/input_manager.h"
#include "xr/types.h"

namespace xrw {

class InputManager final : public xr::InputManager, public platform::InputPoller {
public:
  InputManager(const Core& core, const EventsManager& sessionManager);

  xr::Action<xr::Pose> createActionPose(
      common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
      std::string_view localizedName,
      std::initializer_list<xr::SubactionPath> subactionPaths = {}) override;

  xr::Action<bool> createActionBoolean(
      common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
      std::string_view localizedName,
      std::initializer_list<xr::SubactionPath> subactionPaths = {}) override;

  xr::Action<float> createActionFloat(
      common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
      std::string_view localizedName,
      std::initializer_list<xr::SubactionPath> subactionPaths = {}) override;

  common::Ref<common::RefType::XrActionSet> createActionSet(
      std::string_view name, std::string_view localizedName) override;

  void activateActionSet(common::Ref<common::RefType::XrActionSet>& actionSet) override;

  void deactivateActionSet(common::Ref<common::RefType::XrActionSet>& actionSet) override;

  std::expected<xr::Pose, Error> getActionState(
      xr::Action<xr::Pose>& action, common::Ref<common::RefType::XrSpace>& actionSpace,
      common::Ref<common::RefType::XrSpace>& baseSpace) override;

  std::expected<bool, Error> getActionState(xr::Action<bool>& action) override;

  std::expected<float, Error> getActionState(xr::Action<float>& action) override;

  std::expected<xr::ActionState, Error> getActionState(
      common::Ref<common::RefType::XrAction>& action) override;

  void attachActionSetsToSession() override;

  void pollInputEventsAndActions() override;

private:
  common::Ref<common::RefType::XrAction> allocateAction(
      XrActionSet actionSet, XrActionType type, std::string_view name,
      std::string_view localizedName, std::initializer_list<xr::SubactionPath> subactionPaths);

  const Core& _core;
  const EventsManager& _sessionManager;

  std::vector<XrActiveActionSet> _activeActionSets;

  common::ReferenceCounterWithMetadata<Action> _actionPool;
  common::ReferenceCounterWithMetadata<ActionSet> _actionSetPool;

  std::vector<XrActionSet> _allocatedActionSets;
};

}  // namespace xrw
