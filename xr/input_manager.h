#pragma once

#include <optional>
#include <string_view>
#include <variant>
#include <expected>

#include "lib/buffer/buffer.h"
#include "common/ref/ref.h"
#include "xr/types.h"

namespace xr {

using ActionState = std::variant<bool, float, std::tuple<float, float>>;

enum class XrActionType {
  BOOLEAN,
  FLOAT,
  VECTOR2D,
  POSE,
  HAPTIC
};

// This class represents the interface for a widely supported set of functionalities across XR
// devices. In order to map more sophisticated headsets one should create the dedicated class which
// inheriths from this class.
class InputManager {
public:
  enum class Error {
    SESSION_NOT_FOCUSED,
    ACTION_INACTIVE,
    POSITION_INVALID,
    ORIENTATION_INVALID
  };

  // TODO: Introduce the common::WeakRef.
  virtual common::Ref<common::RefType::XrAction> createAction(
      common::Ref<common::RefType::XrActionSet>& actionSet, XrActionType type, std::string_view name,
      std::string_view localizedName) = 0;

  virtual common::Ref<common::RefType::XrActionSet> createActionSet(
      std::string_view name, std::string_view localizedName) = 0;

  virtual void activateActionSet(common::Ref<common::RefType::XrActionSet>& actionSet) = 0;

  virtual void deactivateActionSet(common::Ref<common::RefType::XrActionSet>& actionSet) = 0;

  virtual void attachActionSetsToSession() = 0;

  virtual std::expected<Pose, Error> getPoseActionState(common::Ref<common::RefType::XrAction>& action, common::Ref<common::RefType::XrSpace>& actionSpace, common::Ref<common::RefType::XrSpace>& baseSpace) = 0;

  virtual std::expected<ActionState, Error> getActionState(common::Ref<common::RefType::XrAction>& action) = 0;
};

}  // namespace xr
