#pragma once

#include <openxr/openxr.h>
#include <span>

#include "openxr_wrapper/graphics_plugin/graphics_plugin.h"

namespace xrw {

std::span<const char* const> getGraphicsExtensions();

std::unique_ptr<GraphicsPlugin> createGraphicsPlugin(XrInstance instance, XrSystemId system);

}  // namespace xrw
