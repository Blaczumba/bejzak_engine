#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <initializer_list>
#include <memory>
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

  xr::Action<Pose> createAction(
      common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
      std::string_view localizedName, PoseInput input,
      std::initializer_list<SubactionPath> subactionPaths = {}) override;

  xr::Action<bool> createAction(
      common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
      std::string_view localizedName, BooleanInput input,
      std::initializer_list<SubactionPath> subactionPaths = {}) override;

  xr::Action<float> createAction(
      common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
      std::string_view localizedName, FloatInput input,
      std::initializer_list<SubactionPath> subactionPaths = {}) override;

  xr::Action<Vector2d> createAction(
      common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
      std::string_view localizedName, Vector2dInput input,
      std::initializer_list<SubactionPath> subactionPaths = {}) override;

  xr::Action<Haptic> createAction(
      common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
      std::string_view localizedName, HapticOutput output,
      std::initializer_list<SubactionPath> subactionPaths = {}) override;

  common::Ref<common::RefType::XrActionSet> createActionSet(
      std::string_view name, std::string_view localizedName) override;

  void activateActionSet(common::Ref<common::RefType::XrActionSet>& actionSet) override;

  void deactivateActionSet(common::Ref<common::RefType::XrActionSet>& actionSet) override;

  std::expected<Pose, Error> getActionState(
      xr::Action<Pose>& action, common::Ref<common::RefType::XrSpace>& actionSpace,
      common::Ref<common::RefType::XrSpace>& baseSpace, int64_t predictedDisplayTime) override;

  std::expected<bool, Error> getActionState(xr::Action<bool>& action) override;

  std::expected<float, Error> getActionState(xr::Action<float>& action) override;

  std::expected<Vector2d, Error> getActionState(xr::Action<Vector2d>& action) override;

  void attachActionSetsToSession() override;

  void pollInputEventsAndActions() override;

private:
  struct InteractionProfileBindings {
    XrPath interactionProfile;
    std::vector<XrActionSuggestedBinding> bindings;
  };

  // Data needed only until the action sets are attached to the session.
  struct Setup {
    explicit Setup(const platform::FileLoader& fileLoader);

    // The tree is parsed in place, so its nodes point into the buffer, which has to outlive it.
    lib::Buffer<std::byte> interactionProfilesBuffer;
    ryml::Tree interactionProfiles;
    std::vector<InteractionProfileBindings> suggestedBindings;
    std::vector<XrActionSet> actionSets;
  };

  common::Ref<common::RefType::XrAction> allocateAction(
      common::Ref<common::RefType::XrActionSet>& actionSet, XrActionType type,
      std::string_view input, std::string_view name, std::string_view localizedName,
      std::initializer_list<SubactionPath> subactionPaths);

  void addSuggestedBindings(
      XrAction action, std::string_view input, std::initializer_list<SubactionPath> subactionPaths);

  void addSuggestedBinding(XrAction action, XrPath interactionProfile, XrPath path);

  const Core& _core;
  const EventsManager& _sessionManager;

  // Null once the action sets are attached to the session.
  std::unique_ptr<Setup> _setup;

  std::vector<XrActiveActionSet> _activeActionSets;

  common::ReferenceCounterWithMetadata<Action> _actionPool;
  common::ReferenceCounterWithMetadata<ActionSet> _actionSetPool;
};

}  // namespace xr::openxr
