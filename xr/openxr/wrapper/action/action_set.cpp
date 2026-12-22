#include "action_set.h"

#include <cassert>
#include <cstdint>
#include <cstring>
#include <openxr/openxr.h>
#include <string_view>
#include <tuple>
#include <utility>

#include "xr/openxr/wrapper/util/check.h"

namespace xr::openxr {

ActionSet::ActionSet(XrActionSet actionSet) noexcept : _actionSet(actionSet) {}

ActionSet ActionSet::create(XrInstance instance, std::string_view actionSetName,
                            std::string_view localizedActionSetName, uint32_t priority) {
  assert(instance != XR_NULL_HANDLE);
  assert(actionSetName.size() < XR_MAX_ACTION_SET_NAME_SIZE);
  assert(localizedActionSetName.size() < XR_MAX_LOCALIZED_ACTION_SET_NAME_SIZE);
  XrActionSetCreateInfo createInfo{.type = XR_TYPE_ACTION_SET_CREATE_INFO, .priority = priority};
  std::memcpy(createInfo.actionSetName, actionSetName.data(), actionSetName.size());
  std::memcpy(createInfo.localizedActionSetName, localizedActionSetName.data(),
              localizedActionSetName.size());
  XrActionSet actionSet;
  CHECK_XRCMD(
      xrCreateActionSet(instance, &createInfo, &actionSet), "Failed to create XrActionSet.");
  return ActionSet(actionSet);
}

ActionSet ActionSet::create(XrInstance instance, const XrActionSetCreateInfo& createInfo) {
  XrActionSet actionSet;
  CHECK_XRCMD(
      xrCreateActionSet(instance, &createInfo, &actionSet), "Failed to create XrActionSet.");
  return ActionSet(actionSet);
}

ActionSet::ActionSet(ActionSet&& other) noexcept
  : _actionSet(std::exchange(other._actionSet, XR_NULL_HANDLE)) {}

ActionSet& ActionSet::operator=(ActionSet&& other) noexcept {
  if (this == &other) [[unlikely]] {
    return *this;
  }

  if (_actionSet != XR_NULL_HANDLE) {
    xrDestroyActionSet(_actionSet);
  }

  _actionSet = std::exchange(other._actionSet, XR_NULL_HANDLE);
  return *this;
}

ActionSet::~ActionSet() {
  if (_actionSet != XR_NULL_HANDLE) {
    xrDestroyActionSet(_actionSet);
  }
}

XrActionSet ActionSet::getActionSet() const noexcept {
  return _actionSet;
}

XrActionSet ActionSet::getXrResource() const noexcept {
  return _actionSet;
}

ActionSetBuilder&& ActionSetBuilder::withName(std::string_view name) && noexcept {
  assert(name.size() < XR_MAX_ACTION_SET_NAME_SIZE);
  std::memcpy(_createInfo.actionSetName, name.data(), name.size());
  return std::move(*this);
}

ActionSetBuilder&& ActionSetBuilder::withLocalizedName(std::string_view localizedName) && noexcept {
  assert(localizedName.size() < XR_MAX_LOCALIZED_ACTION_SET_NAME_SIZE);
  std::memcpy(_createInfo.localizedActionSetName, localizedName.data(), localizedName.size());
  return std::move(*this);
}

ActionSetBuilder&& ActionSetBuilder::withPriority(uint32_t priority) && noexcept {
  _createInfo.priority = priority;
  return std::move(*this);
}

ActionSet ActionSetBuilder::build(XrInstance instance) && {
  assert(instance != XR_NULL_HANDLE && "Instance cannot be XR_NULL_HANDLE.");
  return ActionSet::create(instance, _createInfo);
}

std::tuple<ActionSet, ActionSetMetadata> ActionSetBuilder::buildWithMetadata(
    XrInstance instance) && {
  assert(instance != XR_NULL_HANDLE && "Instance cannot be XR_NULL_HANDLE.");
  return {
    ActionSet::create(instance, _createInfo),
    ActionSetMetadata{.name = _createInfo.actionSetName,
                      .localizedName = _createInfo.localizedActionSetName,
                      .priority = _createInfo.priority}
  };
}

}  // namespace xr::openxr
