#pragma once

#include "common/ref/ref.h"
#include "common/ref/ref_traits.h"
#include "openxr_wrapper/action/action.h"
#include "openxr_wrapper/action/action_set.h"

namespace xrw {

template <typename Resource>
using Ref = common::ResourceRef<Resource>;

template <typename Resource>
using WeakRef = common::WeakResourceRef<Resource>;

static_assert(
    sizeof(common::ResourceRef<ActionSet>) == sizeof(common::Ref<common::RefType::XrActionSet>));
static_assert(
    sizeof(common::WeakResourceRef<ActionSet>) == sizeof(common::Ref<common::RefType::XrActionSet>));

static_assert(sizeof(common::ResourceRef<Action>) == sizeof(common::Ref<common::RefType::XrAction>));
static_assert(
    sizeof(common::WeakResourceRef<Action>) == sizeof(common::Ref<common::RefType::XrAction>));

}  // namespace xrw
