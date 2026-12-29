#pragma once

#include <memory>
#include <openxr/openxr.h>
#include <span>

#include "xr/openxr/graphics_context/graphics_context.h"

namespace xr::openxr {

std::span<const char* const> getGraphicsExtensions();

std::unique_ptr<GraphicsContext> createGraphicsContext(XrInstance instance, XrSystemId system);

}  // namespace xr::openxr
