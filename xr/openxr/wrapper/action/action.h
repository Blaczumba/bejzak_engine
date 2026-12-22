#pragma once

#include <cassert>
#include <initializer_list>
#include <openxr/openxr.h>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

namespace xr::openxr {

class Action {
public:
  Action() noexcept = default;

  static Action create(
      XrActionSet actionSet, XrActionType actionType, std::string_view actionName,
      std::string_view localizedActionName, std::initializer_list<XrPath> subActionPaths = {});

  static Action create(XrActionSet actionSet, const XrActionCreateInfo& createInfo);

  Action(Action&& other) noexcept;

  Action& operator=(Action&& other) noexcept;

  ~Action();

  XrAction getAction() const noexcept;

  XrAction getXrResource() const noexcept;

private:
  Action(XrAction action) noexcept;

  XrAction _action;
};

struct ActionMetadata {
  std::string name;
  XrActionType type;
  std::vector<XrPath> subactionPaths;
  std::string localizedName;
};

class ActionBuilder {
public:
  ActionBuilder() noexcept = default;

  ~ActionBuilder() = default;

  ActionBuilder&& withType(XrActionType type) && noexcept;

  ActionBuilder&& withName(std::string_view name) && noexcept;

  ActionBuilder&& withLocalizedName(std::string_view localizedName) && noexcept;

  ActionBuilder&& withSubactionPaths(std::span<const XrPath> subactionPaths) && noexcept;

  Action build(XrActionSet actionSet) && noexcept;

  std::tuple<Action, ActionMetadata> buildWithMetadata(XrActionSet actionSet) && noexcept;

private:
  XrActionCreateInfo _createInfo{XR_TYPE_ACTION_CREATE_INFO};

  std::vector<XrPath> _subactionPaths;
};

}  // namespace xr::openxr
