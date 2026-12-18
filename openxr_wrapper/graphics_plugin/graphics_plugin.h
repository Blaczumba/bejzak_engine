#pragma once

#include <initializer_list>
#include <openxr/openxr.h>
#include <optional>
#include <span>

#include "graphics/format.h"
#include "platform/file_loader/file_loader.h"
#include "presentation/graphics_plugin.h"
#include "presentation_graphics_communication/presentation_graphics_communication.h"

namespace xrw {

class GraphicsPlugin : public presentation::GraphicsPlugin {
public:
  virtual ~GraphicsPlugin() = default;

  virtual const XrBaseInStructure& getBinding() const = 0;

  virtual std::optional<int64_t> selectFirstSupportedSwapchainFormat(
      XrSession session, std::initializer_list<graphics::Format> formats) const = 0;

  virtual std::optional<int64_t> isSupportedSwapchainFormat(
      XrSession session, graphics::Format format) const = 0;

  virtual void createSwapchainContext(XrSwapchain swapchain, int64_t format, uint32_t width,
                                      uint32_t height, uint32_t layerCount) = 0;

  virtual common::PresentResources getSwapchainContext(XrSwapchain swapchain) = 0;
};

}  // namespace xrw
