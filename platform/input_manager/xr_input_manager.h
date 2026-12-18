#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <optional>
#include <string_view>

#include "lib/buffer/buffer.h"
#include "common/ref/ref.h"

namespace platform {

struct Fov {
  float angleLeft;
  float angleRight;
  float angleUp;
  float angleDown;
};

struct EyeTrackingInfo {
  glm::vec3 position;
  glm::quat orientation;
};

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
class XrInputManager {
public:
  // TODO: Introduce the common::WeakRef.
  virtual common::Ref<common::RefType::XrAction> createAction(
      common::Ref<common::RefType::XrActionSet> actionSet, XrActionType type, std::string_view name,
      std::string_view localizedName) = 0;

  virtual common::Ref<common::RefType::XrActionSet> createActionSet(
      std::string_view name, std::string_view localizedName) = 0;
};

}  // namespace platform
