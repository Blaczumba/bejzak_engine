#include "instance.h"

#include <cassert>
#include <cstdint>
#include <cstring>
#include <memory>
#include <openxr/openxr.h>
#include <span>
#include <string_view>
#include <utility>

#include "xr/openxr/wrapper/util/check.h"

namespace xr::openxr {

Instance::Instance(XrInstance instance) noexcept : _instance(instance) {}

Instance::~Instance() {
  if (_instance != XR_NULL_HANDLE) {
    xrDestroyInstance(_instance);
  }
}

Instance Instance::create(std::string_view engineName, const XrBaseInStructure* platformBinding,
                          std::span<const char* const> extensions) {
  assert(engineName.size() < XR_MAX_APPLICATION_NAME_SIZE);
  XrInstanceCreateInfo create_info = {
    .type = XR_TYPE_INSTANCE_CREATE_INFO,
    .next = platformBinding,
    .applicationInfo = {.apiVersion = XR_CURRENT_API_VERSION},
    .enabledExtensionCount = static_cast<uint32_t>(extensions.size()),
    .enabledExtensionNames = extensions.data()};
  std::memcpy(create_info.applicationInfo.applicationName, engineName.data(), engineName.size());
  XrInstance instance;
  CHECK_XRCMD(xrCreateInstance(&create_info, &instance), "Failed to create XrInstance.");
  return Instance(instance);
}

std::unique_ptr<Instance> Instance::createPtr(
    std::string_view engineName, const XrBaseInStructure* platformExtension,
    std::span<const char* const> extensions) {
  assert(engineName.size() < XR_MAX_APPLICATION_NAME_SIZE);
  XrInstanceCreateInfo create_info = {
    .type = XR_TYPE_INSTANCE_CREATE_INFO,
    .next = platformExtension,
    .applicationInfo = {.apiVersion = XR_CURRENT_API_VERSION},
    .enabledExtensionCount = static_cast<uint32_t>(extensions.size()),
    .enabledExtensionNames = extensions.data()};
  std::memcpy(create_info.applicationInfo.applicationName, engineName.data(), engineName.size());
  XrInstance instance;
  CHECK_XRCMD(xrCreateInstance(&create_info, &instance), "Failed to create XrInstance.");
  return std::unique_ptr<Instance>(new Instance(instance));
}

Instance::Instance(Instance&& other) noexcept
  : _instance(std::exchange(other._instance, XR_NULL_HANDLE)) {}

Instance& Instance::operator=(Instance&& other) noexcept {
  if (this == &other) {
    return *this;
  }

  _instance = std::exchange(other._instance, XR_NULL_HANDLE);
  return *this;
}

XrInstance Instance::getXrInstance() const {
  return _instance;
}

}  // namespace xr::openxr
