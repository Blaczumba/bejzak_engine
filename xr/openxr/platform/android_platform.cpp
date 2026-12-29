#include "android_platform.h"

#include <android_native_app_glue.h>
#include <array>
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include <span>
#include <spdlog/spdlog.h>

namespace xr::openxr {

AndroidPlatform::AndroidPlatform(struct android_app* app) noexcept : _app(app) {
  PFN_xrInitializeLoaderKHR initialize_loader = nullptr;
  if (XR_SUCCEEDED(xrGetInstanceProcAddr(
          XR_NULL_HANDLE, "xrInitializeLoaderKHR",
          reinterpret_cast<PFN_xrVoidFunction*>(&initialize_loader)))) [[likely]] {
    XrLoaderInitInfoAndroidKHR loader_init_info_android = {
      .type = XR_TYPE_LOADER_INIT_INFO_ANDROID_KHR,
      .applicationVM = _app->activity->vm,
      .applicationContext = _app->activity->clazz};
    initialize_loader(
        reinterpret_cast<const XrLoaderInitInfoBaseHeaderKHR*>(&loader_init_info_android));
  }

  _instance_create_info_android = XrInstanceCreateInfoAndroidKHR{
    .type = XR_TYPE_INSTANCE_CREATE_INFO_ANDROID_KHR,
    .applicationVM = _app->activity->vm,
    .applicationActivity = _app->activity->clazz};
}

std::span<const char* const> AndroidPlatform::getExtensions() const {
  static constexpr std::array platformExtensions = {XR_KHR_ANDROID_CREATE_INSTANCE_EXTENSION_NAME};
  return platformExtensions;
}

const XrBaseInStructure* AndroidPlatform::getBinding() const {
  return reinterpret_cast<const XrBaseInStructure*>(&_instance_create_info_android);
}

}  // namespace xr::openxr
