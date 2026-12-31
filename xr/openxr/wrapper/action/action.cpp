#include "action.h"

#include <cassert>
#include <cstdint>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <openxr/openxr.h>
#include <span>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include "xr/openxr/util/check.h"

namespace xr::openxr {

Action::Action(XrAction action) noexcept : _action(action) {}

Action Action::create(
    XrActionSet actionSet, XrActionType actionType, std::string_view actionName,
    std::string_view localizedActionName, std::initializer_list<XrPath> subActionPaths) {
  assert(actionSet != XR_NULL_HANDLE);
  assert(actionName.size() < XR_MAX_ACTION_NAME_SIZE);
  assert(localizedActionName.size() < XR_MAX_LOCALIZED_ACTION_NAME_SIZE);
  XrActionCreateInfo createInfo{
    .type = XR_TYPE_ACTION_CREATE_INFO,
    .actionType = actionType,
    .countSubactionPaths = static_cast<uint32_t>(subActionPaths.size()),
    .subactionPaths = !empty(subActionPaths) ? subActionPaths.begin() : nullptr};
  std::memcpy(createInfo.actionName, actionName.data(), actionName.size());
  std::memcpy(
      createInfo.localizedActionName, localizedActionName.data(), localizedActionName.size());
  XrAction action;
  CHECK_XRCMD(xrCreateAction(actionSet, &createInfo, &action), "Failed to create XrAction.");
  return Action(action);
}

Action Action::create(XrActionSet actionSet, const XrActionCreateInfo& createInfo) {
  XrAction action;
  CHECK_XRCMD(xrCreateAction(actionSet, &createInfo, &action), "Failed to create XrAction.");
  return Action(action);
}

Action::Action(Action&& other) noexcept : _action(std::exchange(other._action, XR_NULL_HANDLE)) {}

Action& Action::operator=(Action&& other) {
  if (this == &other) [[unlikely]] {
    return *this;
  }

  if (_action != XR_NULL_HANDLE) {
    CHECK_XRCMD(xrDestroyAction(_action), "Failed to destroy XrAction.");
  }

  _action = std::exchange(other._action, XR_NULL_HANDLE);
  return *this;
}

Action::~Action() {
  if (_action != XR_NULL_HANDLE) {
    xrDestroyAction(_action);
  }
}

XrAction Action::getAction() const noexcept {
  return _action;
}

XrAction Action::getXrResource() const noexcept {
  return _action;
}

ActionBuilder&& ActionBuilder::withType(XrActionType type) && noexcept {
  _createInfo.actionType = type;
  return std::move(*this);
}

ActionBuilder&& ActionBuilder::withName(std::string_view name) && noexcept {
  assert(name.size() < XR_MAX_ACTION_NAME_SIZE);
  std::memcpy(_createInfo.actionName, name.data(), name.size());
  return std::move(*this);
}

ActionBuilder&& ActionBuilder::withLocalizedName(std::string_view localizedName) && noexcept {
  assert(localizedName.size() < XR_MAX_LOCALIZED_ACTION_NAME_SIZE);
  std::memcpy(_createInfo.localizedActionName, localizedName.data(), localizedName.size());
  return std::move(*this);
}

ActionBuilder&& ActionBuilder::withSubactionPaths(
    std::span<const XrPath> subactionPaths) && noexcept {
  _subactionPaths = std::vector<XrPath>(std::cbegin(subactionPaths), std::cend(subactionPaths));
  return std::move(*this);
}

Action ActionBuilder::build(XrActionSet actionSet) && noexcept {
  assert(actionSet != XR_NULL_HANDLE && "Action Set cannot be XR_NULL_HANDLE.");
  _createInfo.countSubactionPaths = static_cast<uint32_t>(_subactionPaths.size());
  _createInfo.subactionPaths = _subactionPaths.data();
  return Action::create(actionSet, _createInfo);
}

std::tuple<Action, ActionMetadata> ActionBuilder::buildWithMetadata(
    XrActionSet actionSet) && noexcept {
  assert(actionSet != XR_NULL_HANDLE && "Action Set cannot be XR_NULL_HANDLE.");
  _subactionPaths.shrink_to_fit();
  _createInfo.countSubactionPaths = static_cast<uint32_t>(_subactionPaths.size());
  _createInfo.subactionPaths = !_subactionPaths.empty() ? _subactionPaths.data() : nullptr;
  return {
    Action::create(actionSet, _createInfo),
    ActionMetadata{.name = _createInfo.actionName,
                   .type = _createInfo.actionType,
                   .subactionPaths = std::move(_subactionPaths),
                   .localizedName = _createInfo.localizedActionName}
  };
}

}  // namespace xr::openxr
