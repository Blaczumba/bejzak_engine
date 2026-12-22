#pragma once

#include <utility>

#include "common/ref/ref.h"
#include "common/ref/ref_traits.h"

namespace xr {

template <typename T>
class Action {
public:
  Action(common::Ref<common::RefType::XrAction>&& ref) noexcept : _ref(std::move(ref)) {}

  common::Ref<common::RefType::XrAction>& getRef() {
    return _ref;
  }

private:
  common::Ref<common::RefType::XrAction> _ref;
};

}  // namespace xr
