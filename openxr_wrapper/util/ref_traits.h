#pragma once

#include <openxr/openxr.h>
#include <tuple>

#include "common/ref/ref_traits.h"
#include "openxr_wrapper/action/action.h"
#include "openxr_wrapper/action/action_set.h"
#include "openxr_wrapper/space/space.h"

namespace xrw {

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

}  // namespace xrw

template <>
struct common::ResourceTraits<xrw::ActionSet>
  : xrw::XrResourceTraits<xrw::ActionSet, common::RefType::XrActionSet, XrActionSet,
                          xrw::ActionSetMetadata> {};

template <>
struct common::ResourceTraits<xrw::Action>
    : xrw::XrResourceTraits<xrw::Action, common::RefType::XrAction, XrAction, xrw::ActionMetadata> {};

template <>
struct common::ResourceTraits<xrw::Space>
    : xrw::XrResourceTraits<xrw::Space, common::RefType::XrSpace, XrSpace, xrw::SpaceMetadata> {};
