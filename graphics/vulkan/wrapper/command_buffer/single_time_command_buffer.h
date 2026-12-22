#pragma once

#include "graphics/vulkan/wrapper/command_buffer/command_buffer.h"
#include "graphics/vulkan/wrapper/command_buffer/command_pool.h"
#include "graphics/vulkan/wrapper/logical_device/logical_device.h"
#include "graphics/vulkan/wrapper/synchronization/fence.h"

namespace graphics::vulkan {

class SingleTimeCommandBuffer final : public CommandBuffer {
public:
  explicit SingleTimeCommandBuffer(
      const CommandPool& commandPool, QueueType queueType = QueueType::UNIVERSAL);

  ~SingleTimeCommandBuffer();

  SingleTimeCommandBuffer(const SingleTimeCommandBuffer&) = delete;

  SingleTimeCommandBuffer& operator=(const SingleTimeCommandBuffer&) = delete;

  SingleTimeCommandBuffer(SingleTimeCommandBuffer&&) = delete;

  SingleTimeCommandBuffer& operator=(SingleTimeCommandBuffer&&) = delete;

private:
  Fence _fence;
  const QueueType _queueType;
};

}  // namespace graphics::vulkan
