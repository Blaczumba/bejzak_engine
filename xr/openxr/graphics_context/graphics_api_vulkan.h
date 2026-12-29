#pragma once

#include <memory>
#include <openxr/openxr.h>
#include <span>

#include "xr/openxr/graphics_context/graphics_api.h"
#include "xr/openxr/graphics_context/graphics_context.h"

namespace xr::openxr {

class GraphicsApiVulkan final : public GraphicsApi {
public:
  std::span<const char* const> getExtensions() const override;

  std::unique_ptr<GraphicsContext> createContext(
      XrInstance instance, XrSystemId systemId) const override;
};

}  // namespace xr::openxr
