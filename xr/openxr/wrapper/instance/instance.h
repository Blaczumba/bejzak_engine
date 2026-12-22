#pragma once

#include <memory>
#include <openxr/openxr.h>
#include <span>
#include <string_view>

namespace xr::openxr {

class Instance {
  Instance(XrInstance instance) noexcept;

public:
  ~Instance();

  static Instance create(std::string_view engineName, const XrBaseInStructure* platformBinding,
                         std::span<const char* const> extensions);

  static std::unique_ptr<Instance> createPtr(
      std::string_view engineName, const XrBaseInStructure* platformExtension,
      std::span<const char* const> extensions);

  Instance(Instance&& other) noexcept;

  Instance& operator=(Instance&& other) noexcept;

  XrInstance getXrInstance() const;

private:
  XrInstance _instance = XR_NULL_HANDLE;
};

}  // namespace xr::openxr
