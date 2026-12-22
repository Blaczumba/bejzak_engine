#pragma once

#include <cstdint>
#include <openxr/openxr.h>
#include <string>
#include <string_view>
#include <tuple>

namespace xr::openxr {

class ActionSet {
public:
  ActionSet() noexcept = default;

  static ActionSet create(XrInstance instance, std::string_view actionSetName,
                          std::string_view localizedActionSetName, uint32_t priority);

  static ActionSet create(XrInstance instance, const XrActionSetCreateInfo& createInfo);

  ActionSet(ActionSet&& other) noexcept;

  ActionSet& operator=(ActionSet&& other) noexcept;

  ~ActionSet();

  XrActionSet getActionSet() const noexcept;

  XrActionSet getXrResource() const noexcept;

private:
  ActionSet(XrActionSet actionSet) noexcept;

  XrActionSet _actionSet = XR_NULL_HANDLE;
};

struct ActionSetMetadata {
  std::string name;
  std::string localizedName;
  uint32_t priority;
};

class ActionSetBuilder {
public:
  ActionSetBuilder() noexcept = default;

  ~ActionSetBuilder() = default;

  ActionSetBuilder&& withName(std::string_view name) && noexcept;

  ActionSetBuilder&& withLocalizedName(std::string_view localizedName) && noexcept;

  ActionSetBuilder&& withPriority(uint32_t priority) && noexcept;

  ActionSet build(XrInstance instance) &&;

  std::tuple<ActionSet, ActionSetMetadata> buildWithMetadata(XrInstance instance) &&;

private:
  XrActionSetCreateInfo _createInfo{XR_TYPE_ACTION_SET_CREATE_INFO};
};

}  // namespace xr::openxr
