#pragma once

#include "common/ref/ref.h"
#include "common/ref/ref_traits.h"
#include "xr/openxr/wrapper/action/action.h"
#include "xr/openxr/wrapper/action/action_set.h"
#include "xr/openxr/wrapper/space/space.h"
#include "xr/openxr/wrapper/util/ref_traits.h"

namespace xr::openxr {

template <typename Resource>
using Ref = common::ResourceRef<Resource>;

template <typename Resource>
using WeakRef = common::WeakResourceRef<Resource>;

static_assert(
    sizeof(common::ResourceRef<ActionSet>) == sizeof(common::Ref<common::RefType::XrActionSet>));
static_assert(sizeof(common::WeakResourceRef<ActionSet>)
              == sizeof(common::Ref<common::RefType::XrActionSet>));

static_assert(
    sizeof(common::ResourceRef<Action>) == sizeof(common::Ref<common::RefType::XrAction>));
static_assert(
    sizeof(common::WeakResourceRef<Action>) == sizeof(common::Ref<common::RefType::XrAction>));

static_assert(sizeof(common::ResourceRef<Space>) == sizeof(common::Ref<common::RefType::XrSpace>));
static_assert(
    sizeof(common::WeakResourceRef<Space>) == sizeof(common::Ref<common::RefType::XrSpace>));

}  // namespace xr::openxr
