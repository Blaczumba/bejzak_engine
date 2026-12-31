#pragma once

#include <cstdint>
#include <expected>
#include <initializer_list>
#include <string_view>

#include "common/ref/ref.h"
#include "common/ref/ref_traits.h"
#include "xr/action.h"
#include "xr/types.h"

namespace xr {

class InputManager {
public:
  enum class Error {
    SESSION_NOT_FOCUSED,
    ACTION_INACTIVE,
    POSITION_INVALID,
    ORIENTATION_INVALID
  };

  // TODO: Introduce the common::WeakRef.
  virtual Action<Pose> createAction(
      common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
      std::string_view localizedName, PoseInput input,
      std::initializer_list<SubactionPath> subactionPaths = {}) = 0;

  virtual Action<bool> createAction(
      common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
      std::string_view localizedName, BooleanInput input,
      std::initializer_list<SubactionPath> subactionPaths = {}) = 0;

  virtual Action<float> createAction(
      common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
      std::string_view localizedName, FloatInput input,
      std::initializer_list<SubactionPath> subactionPaths = {}) = 0;

  virtual Action<Vector2d> createAction(
      common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
      std::string_view localizedName, Vector2dInput input,
      std::initializer_list<SubactionPath> subactionPaths = {}) = 0;

  virtual Action<Haptic> createAction(
      common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
      std::string_view localizedName, HapticOutput output,
      std::initializer_list<SubactionPath> subactionPaths = {}) = 0;

  virtual common::Ref<common::RefType::XrActionSet> createActionSet(
      std::string_view name, std::string_view localizedName) = 0;

  virtual void activateActionSet(common::Ref<common::RefType::XrActionSet>& actionSet) = 0;

  virtual void deactivateActionSet(common::Ref<common::RefType::XrActionSet>& actionSet) = 0;

  // Suggests the bindings of all the created actions, which have to be still alive, and attaches
  // all the created action sets. Has to be called once, after creating all of them.
  virtual void attachActionSetsToSession() = 0;

  // Returns the pose of the action space in the base space at the predictedDisplayTime, which comes
  // from the presentation::FrameInfo of the current frame.
  virtual std::expected<Pose, Error> getActionState(
      Action<Pose>& action, common::Ref<common::RefType::XrSpace>& actionSpace,
      common::Ref<common::RefType::XrSpace>& baseSpace, int64_t predictedDisplayTime) = 0;

  virtual std::expected<bool, Error> getActionState(Action<bool>& action) = 0;

  virtual std::expected<float, Error> getActionState(Action<float>& action) = 0;

  virtual std::expected<Vector2d, Error> getActionState(Action<Vector2d>& action) = 0;
};

}  // namespace xr
