#pragma once

#include <cstddef>
#include <expected>
#include <initializer_list>
#include <openxr/openxr.h>
#include <ryml.hpp>
#include <string_view>
#include <vector>

#include "common/ref/ref.h"
#include "common/ref/ref_traits.h"
#include "common/ref/reference_counter_with_metadata.h"
#include "lib/buffer/buffer.h"
#include "platform/file_loader/file_loader.h"
#include "platform/input_manager/input_poller.h"
#include "xr/action.h"
#include "xr/input_manager.h"
#include "xr/openxr/core/core.h"
#include "xr/openxr/platform/events_manager.h"
#include "xr/openxr/util/ref.h"
#include "xr/openxr/wrapper/action/action.h"
#include "xr/openxr/wrapper/action/action_set.h"
#include "xr/types.h"

namespace xr::openxr {

class InputManager final : public xr::InputManager, public platform::InputPoller {
public:
  InputManager(const Core& core, const EventsManager& sessionManager,
               const platform::FileLoader& fileLoader);

  xr::Action<Pose> createActionPose(
      common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
      std::string_view localizedName,
      std::initializer_list<SubactionPath> subactionPaths = {}) override;

  xr::Action<bool> createActionBoolean(
      common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
      std::string_view localizedName,
      std::initializer_list<SubactionPath> subactionPaths = {}) override;

  xr::Action<float> createActionFloat(
      common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
      std::string_view localizedName,
      std::initializer_list<SubactionPath> subactionPaths = {}) override;

  common::Ref<common::RefType::XrActionSet> createActionSet(
      std::string_view name, std::string_view localizedName) override;

  void activateActionSet(common::Ref<common::RefType::XrActionSet>& actionSet) override;

  void deactivateActionSet(common::Ref<common::RefType::XrActionSet>& actionSet) override;

  std::expected<Pose, Error> getActionState(
      xr::Action<Pose>& action, common::Ref<common::RefType::XrSpace>& actionSpace,
      common::Ref<common::RefType::XrSpace>& baseSpace) override;

  std::expected<bool, Error> getActionState(xr::Action<bool>& action) override;

  std::expected<float, Error> getActionState(xr::Action<float>& action) override;

  std::expected<ActionState, Error> getActionState(
      common::Ref<common::RefType::XrAction>& action) override;

  void attachActionSetsToSession() override;

  void pollInputEventsAndActions() override;

private:
  common::Ref<common::RefType::XrAction> allocateAction(
      XrActionSet actionSet, XrActionType type, std::string_view name,
      std::string_view localizedName, std::initializer_list<SubactionPath> subactionPaths);

  const Core& _core;
  const EventsManager& _sessionManager;

  // The tree is parsed in place, so its nodes point into the buffer, which has to outlive it.
  lib::Buffer<std::byte> _interactionProfilesBuffer;
  ryml::Tree _interactionProfiles;

  std::vector<XrActiveActionSet> _activeActionSets;

  common::ReferenceCounterWithMetadata<Action> _actionPool;
  common::ReferenceCounterWithMetadata<ActionSet> _actionSetPool;

  std::vector<XrActionSet> _allocatedActionSets;
};

}  // namespace xr::openxr
