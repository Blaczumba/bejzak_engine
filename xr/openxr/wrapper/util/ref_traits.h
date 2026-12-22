#pragma once

#include <openxr/openxr.h>
#include <tuple>

#include "common/ref/ref_traits.h"
#include "xr/openxr/wrapper/action/action.h"
#include "xr/openxr/wrapper/action/action_set.h"
#include "xr/openxr/wrapper/space/space.h"

namespace xr::openxr {

template <typename T>
using XrObjectFor = typename common::ResourceTraits<T>::XrObject;

// Adds the OpenXR accessors to Ref<Resource> and WeakRef<Resource>.
template <typename Resource, typename Self>
class XrRefAccessors {
public:
  XrObjectFor<Resource> getXrResource() const {
    return (*static_cast<const Self&>(*this)).getXrResource();
  }

  std::tuple<XrObjectFor<Resource>, const common::MetadataFor<Resource>&>
  getXrResourceWithMetadata() const {
    const auto [resource, metadata] = static_cast<const Self&>(*this).getResourceWithMetadata();
    return {resource.getXrResource(), metadata};
  }
};

template <typename Resource, common::RefType type, typename XrObjectType, typename MetadataType>
struct XrResourceTraits {
  static constexpr common::RefType erasedType = type;
  using Metadata = MetadataType;
  using XrObject = XrObjectType;

  template <typename Self>
  using RefExtension = XrRefAccessors<Resource, Self>;
};

}  // namespace xr::openxr

template <>
struct common::ResourceTraits<xr::openxr::ActionSet>
  : xr::openxr::XrResourceTraits<xr::openxr::ActionSet, common::RefType::XrActionSet, XrActionSet,
                                 xr::openxr::ActionSetMetadata> {};

template <>
struct common::ResourceTraits<xr::openxr::Action>
  : xr::openxr::XrResourceTraits<xr::openxr::Action, common::RefType::XrAction, XrAction,
                                 xr::openxr::ActionMetadata> {};

template <>
struct common::ResourceTraits<xr::openxr::Space>
  : xr::openxr::XrResourceTraits<xr::openxr::Space, common::RefType::XrSpace, XrSpace,
                                 xr::openxr::SpaceMetadata> {};
