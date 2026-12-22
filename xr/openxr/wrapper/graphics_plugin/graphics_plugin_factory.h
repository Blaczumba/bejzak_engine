#pragma once

#include <memory>
#include <openxr/openxr.h>
#include <span>

#include "xr/openxr/wrapper/graphics_plugin/graphics_plugin.h"

namespace xr::openxr {

std::span<const char* const> getGraphicsExtensions();

std::unique_ptr<GraphicsPlugin> createGraphicsPlugin(XrInstance instance, XrSystemId system);

}  // namespace xr::openxr
