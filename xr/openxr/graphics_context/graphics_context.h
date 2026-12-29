#pragma once

#include <cstdint>
#include <initializer_list>
#include <openxr/openxr.h>
#include <optional>

#include "graphics/format.h"
#include "presentation/graphics_context.h"
#include "presentation/present_resources.h"

namespace xr::openxr {

class GraphicsContext : public presentation::GraphicsContext {
public:
  virtual ~GraphicsContext() = default;

  virtual const XrBaseInStructure& getBinding() const = 0;

  virtual std::optional<int64_t> selectFirstSupportedSwapchainFormat(
      XrSession session, std::initializer_list<graphics::Format> formats) const = 0;

  virtual std::optional<int64_t> isSupportedSwapchainFormat(
      XrSession session, graphics::Format format) const = 0;

  virtual void createSwapchainContext(XrSwapchain swapchain, int64_t format, uint32_t width,
                                      uint32_t height, uint32_t layerCount) = 0;

  virtual presentation::PresentResources getSwapchainContext(XrSwapchain swapchain) = 0;
};

}  // namespace xr::openxr
