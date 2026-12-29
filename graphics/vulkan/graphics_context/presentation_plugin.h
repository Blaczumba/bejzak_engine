#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <vulkan/vulkan.h>

#include "graphics/vulkan/wrapper/builders/submit_info_builder.h"
#include "graphics/vulkan/wrapper/logical_device/logical_device.h"
#include "graphics/vulkan/wrapper/swapchain/swapchain.h"
#include "graphics/vulkan/wrapper/synchronization/semaphore.h"
#include "lib/buffer/buffer.h"
#include "presentation/present_resources.h"
#include "presentation/presentation_plugin.h"

namespace graphics::vulkan {

constexpr size_t MAX_FRAMES_IN_FLIGHT = 3;

class PresentationPlugin : public presentation::PresentationPlugin {
  PresentationPlugin(Swapchain&& swapchain, std::span<Semaphore> imageAvailableSemaphores,
                     lib::Buffer<Semaphore>&& renderFinishedSemaphores);

public:
  PresentationPlugin() noexcept = default;

  ~PresentationPlugin() override = default;

  PresentationPlugin(PresentationPlugin&& other) noexcept;

  PresentationPlugin& operator=(PresentationPlugin&& other) noexcept;

  static PresentationPlugin create(
      const LogicalDevice& logicalDevice, VkSurfaceKHR surface, uint32_t width, uint32_t height);

  static std::unique_ptr<PresentationPlugin> createPtr(
      const LogicalDevice& logicalDevice, VkSurfaceKHR surface, uint32_t width, uint32_t height);

  uint32_t acquireNextImage() override;

  void present() const override;

  presentation::PresentResources getPresentResources() override;

  void synchronizeSubmit(SubmitInfoOwningBuilder* submitInfoBuilder) const;

  void setCurrentFrame(uint8_t frame);

private:
  Swapchain _swapchain;

  uint8_t _currentFrame = 0;
  std::array<Semaphore, MAX_FRAMES_IN_FLIGHT> _imageAvailableSemaphores;
  uint32_t _imageIndex = 0;
  // TODO: Change to std::inplace_vector.
  lib::Buffer<Semaphore> _renderFinishedSemaphores;
};

}  // namespace graphics::vulkan
