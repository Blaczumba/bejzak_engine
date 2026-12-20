#pragma once

#include <typeindex>
#include <unordered_map>
#include <vector>
#include <string_view>

#include "common/ref/reference_counter_with_metadata.h"
#include "xr/input_manager.h"
#include "platform/input_manager/input_poller.h"
#include "openxr_wrapper/platform/events_manager.h"
#include "openxr_wrapper/action/action_set.h"
#include "openxr_wrapper/util/ref.h"
#include "openxr_wrapper/core/core.h"

namespace xrw {

class InputManager final : public xr::InputManager, public platform::InputPoller {
public:
  InputManager(const Core& core, const EventsManager& sessionManager);

  common::Ref<common::RefType::XrAction> createAction(
      common::Ref<common::RefType::XrActionSet>& actionSet, xr::XrActionType type,
      std::string_view name, std::string_view localizedName) override;

  common::Ref<common::RefType::XrActionSet> createActionSet(
      std::string_view name, std::string_view localizedName) override;

   void activateActionSet(common::Ref<common::RefType::XrActionSet>& actionSet) override;

   void deactivateActionSet(common::Ref<common::RefType::XrActionSet>& actionSet) override;

   std::expected<xr::Pose, Error> getPoseActionState(common::Ref<common::RefType::XrAction>& action, common::Ref<common::RefType::XrSpace>& actionSpace, common::Ref<common::RefType::XrSpace>& baseSpace) override;

   std::expected<xr::ActionState, Error> getActionState(common::Ref<common::RefType::XrAction>& action) override;

   void attachActionSetsToSession() override;

   void pollInputEventsAndActions() override;

private:
  const Core& _core;
  const EventsManager& _sessionManager;

  std::vector<XrActiveActionSet> _activeActionSets;

  common::ReferenceCounterWithMetadata<Action> _actionPool;
  common::ReferenceCounterWithMetadata<ActionSet> _actionSetPool;

  std::vector<XrActionSet> _allocatedActionSets;
};

}  // namespace xrw
