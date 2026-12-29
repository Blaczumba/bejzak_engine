#include "graphics/vulkan/graphics_context/presentation_plugin.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <iterator>
#include <memory>
#include <span>
#include <utility>
#include <vulkan/vulkan.h>

#include "graphics/vulkan/wrapper/builders/submit_info_builder.h"
#include "graphics/vulkan/wrapper/logical_device/logical_device.h"
#include "graphics/vulkan/wrapper/swapchain/swapchain.h"
#include "graphics/vulkan/wrapper/synchronization/semaphore.h"
#include "graphics/vulkan/wrapper/util/check.h"
#include "lib/buffer/buffer.h"
#include "presentation/present_resources.h"

namespace graphics::vulkan {

PresentationPlugin::PresentationPlugin(
    Swapchain&& swapchain, std::span<Semaphore> imageAvailableSemaphores,
    lib::Buffer<Semaphore>&& renderFinishedSemaphores)
  : _swapchain(std::move(swapchain)),
    _renderFinishedSemaphores(std::move(renderFinishedSemaphores)) {
  std::copy(std::make_move_iterator(imageAvailableSemaphores.begin()),
            std::make_move_iterator(imageAvailableSemaphores.end()),
            _imageAvailableSemaphores.begin());
}

PresentationPlugin::PresentationPlugin(PresentationPlugin&& other) noexcept
  : _swapchain(std::move(other._swapchain)), _currentFrame(other._currentFrame),
    _imageAvailableSemaphores(std::move(other._imageAvailableSemaphores)),
    _imageIndex(other._imageIndex),
    _renderFinishedSemaphores(std::move(other._renderFinishedSemaphores)) {}

PresentationPlugin& PresentationPlugin::operator=(PresentationPlugin&& other) noexcept {
  if (this == &other) {
    return *this;
  }

  _swapchain = std::move(other._swapchain);
  _currentFrame = other._currentFrame;
  _imageAvailableSemaphores = std::move(other._imageAvailableSemaphores);
  _imageIndex = other._imageIndex;
  _renderFinishedSemaphores = std::move(other._renderFinishedSemaphores);
  return *this;
}

PresentationPlugin PresentationPlugin::create(
    const LogicalDevice& logicalDevice, VkSurfaceKHR surface, uint32_t width, uint32_t height) {
  Swapchain swapchain = SwapchainBuilder()
                            .withPreferredPresentMode(VK_PRESENT_MODE_MAILBOX_KHR)
                            .build(logicalDevice, surface, VkExtent2D{width, height});

  std::array<Semaphore, MAX_FRAMES_IN_FLIGHT> imageAvailableSemaphores;
  lib::Buffer<Semaphore> renderFinishedSemaphores(swapchain.getImagesCount());

  for (Semaphore& semaphore : imageAvailableSemaphores) {
    semaphore = SemaphoreBuilder().withType(VK_SEMAPHORE_TYPE_BINARY).build(logicalDevice);
  }
  for (Semaphore& semaphore : renderFinishedSemaphores) {
    semaphore = SemaphoreBuilder().withType(VK_SEMAPHORE_TYPE_BINARY).build(logicalDevice);
  }
  return PresentationPlugin(
      std::move(swapchain), imageAvailableSemaphores, std::move(renderFinishedSemaphores));
}

std::unique_ptr<PresentationPlugin> PresentationPlugin::createPtr(
    const LogicalDevice& logicalDevice, VkSurfaceKHR surface, uint32_t width, uint32_t height) {
  return std::make_unique<PresentationPlugin>(
      PresentationPlugin::create(logicalDevice, surface, width, height));
}

uint32_t PresentationPlugin::acquireNextImage() {
  CHECK_VKCMD(_swapchain.acquireNextImage(
                  _imageAvailableSemaphores[_currentFrame].getVkSemaphore(), &_imageIndex),
              "Failed to acquire next image from swapchain.");
  return _imageIndex;
}

void PresentationPlugin::present() const {
  CHECK_VKCMD(
      _swapchain.present(_imageIndex, _renderFinishedSemaphores[_imageIndex].getVkSemaphore()),
      "Failed to present swapchain image.");
}

presentation::PresentResources PresentationPlugin::getPresentResources() {
  const auto [width, height] = _swapchain.getExtent();
  std::span<const VkImageView> imageViews = _swapchain.getImageViews();
  return presentation::PresentResources{
    .imageFormat = static_cast<int64_t>(_swapchain.getVkFormat()),
    .width = width,
    .height = height,
    .numLayers = 1,
    .imageViews = imageViews.data(),
    .imageViewsCount = static_cast<uint32_t>(imageViews.size()),
    .multiview = false,
  };
}

void PresentationPlugin::synchronizeSubmit(SubmitInfoOwningBuilder* submitInfoBuilder) const {
  submitInfoBuilder
      ->withWaitSemaphores({_imageAvailableSemaphores[_currentFrame].getVkSemaphore()},
                           {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT})
      .withSignalSemaphores({_renderFinishedSemaphores[_imageIndex].getVkSemaphore()});
}

void PresentationPlugin::setCurrentFrame(uint8_t frame) {
  _currentFrame = frame;
}

}  // namespace graphics::vulkan
