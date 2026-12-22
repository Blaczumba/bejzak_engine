#pragma once

#include <expected>
#include <initializer_list>
#include <string_view>
#include <tuple>
#include <variant>

#include "common/ref/ref.h"
#include "common/ref/ref_traits.h"
#include "xr/action.h"
#include "xr/types.h"

namespace xr {

using ActionState = std::variant<bool, float, std::tuple<float, float>>;

class InputManager {
public:
  enum class Error {
    SESSION_NOT_FOCUSED,
    ACTION_INACTIVE,
    POSITION_INVALID,
    ORIENTATION_INVALID
  };

  // TODO: Introduce the common::WeakRef.
  virtual Action<Pose> createActionPose(
      common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
      std::string_view localizedName, std::initializer_list<SubactionPath> subactionPaths = {}) = 0;

  virtual Action<bool> createActionBoolean(
      common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
      std::string_view localizedName, std::initializer_list<SubactionPath> subactionPaths = {}) = 0;

  virtual Action<float> createActionFloat(
      common::Ref<common::RefType::XrActionSet>& actionSet, std::string_view name,
      std::string_view localizedName, std::initializer_list<SubactionPath> subactionPaths = {}) = 0;

  virtual common::Ref<common::RefType::XrActionSet> createActionSet(
      std::string_view name, std::string_view localizedName) = 0;

  virtual void activateActionSet(common::Ref<common::RefType::XrActionSet>& actionSet) = 0;

  virtual void deactivateActionSet(common::Ref<common::RefType::XrActionSet>& actionSet) = 0;

  virtual void attachActionSetsToSession() = 0;

  virtual std::expected<Pose, Error> getActionState(
      Action<Pose>& action, common::Ref<common::RefType::XrSpace>& actionSpace,
      common::Ref<common::RefType::XrSpace>& baseSpace) = 0;

  virtual std::expected<bool, Error> getActionState(Action<bool>& action) = 0;

  virtual std::expected<float, Error> getActionState(Action<float>& action) = 0;

  virtual std::expected<ActionState, Error> getActionState(
      common::Ref<common::RefType::XrAction>& action) = 0;
};

}  // namespace xr
