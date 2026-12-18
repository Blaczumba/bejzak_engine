#pragma once

#include <typeindex>
#include <unordered_map>
#include <vector>
#include <string_view>

#include "common/ref/reference_counter_with_metadata.h"
#include "platform/input_manager/xr_input_manager.h"
#include "openxr_wrapper/platform/events_manager.h"
#include "openxr_wrapper/action/action_set.h"
#include "openxr_wrapper/input_manager/action.h"
#include "openxr_wrapper/util/ref.h"
#include "openxr_wrapper/core/core.h"

namespace xrw {

class XrInputManager final : public platform::XrInputManager {
public:
  XrInputManager(const Core& core, const EventsManager& sessionManager);

  common::Ref<common::RefType::XrAction> createAction(
      common::Ref<common::RefType::XrActionSet> actionSet, platform::XrActionType type,
      std::string_view name, std::string_view localizedName) override;

  common::Ref<common::RefType::XrActionSet> createActionSet(
      std::string_view name, std::string_view localizedName) override;

private:
  const Core& _core;
  const EventsManager& _sessionManager;

  common::ReferenceCounterWithMetadata<Action> _actionPool;
  common::ReferenceCounterWithMetadata<ActionSet> _actionSetPool;
};

}  // namespace xrw
