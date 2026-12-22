#include "graphics/vulkan/wrapper/command_buffer/single_time_command_buffer.h"

#include <vulkan/vulkan.h>

#include "graphics/vulkan/wrapper/builders/command_buffer_begin_info_builder.h"
#include "graphics/vulkan/wrapper/builders/submit_info_builder.h"
#include "graphics/vulkan/wrapper/command_buffer/command_buffer.h"
#include "graphics/vulkan/wrapper/command_buffer/command_pool.h"
#include "graphics/vulkan/wrapper/logical_device/logical_device.h"
#include "graphics/vulkan/wrapper/synchronization/fence.h"
#include "graphics/vulkan/wrapper/util/check.h"

namespace graphics::vulkan {

SingleTimeCommandBuffer::SingleTimeCommandBuffer(
    const CommandPool& commandPool, QueueType queueType)
  : CommandBuffer(
        CommandBuffer::create(commandPool.shared_from_this(), VK_COMMAND_BUFFER_LEVEL_PRIMARY)),
    _fence(FenceBuilder().build(commandPool.getLogicalDevice())), _queueType(queueType) {
  CHECK_VKCMD(begin(CommandBufferBeginInfoNonOwningBuilder()
                        .withFlags(VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT)
                        .build()),
              "Failed to begin single time command buffer.");
}

SingleTimeCommandBuffer::~SingleTimeCommandBuffer() {
  CHECK_VKCMD(end(), "Failed to end single time command buffer.");
  CHECK_VKCMD(SubmitInfoNonOwningBuilder()
                  .withCommandBuffers({&_commandBuffer, 1})
                  .submitQueue(
                      _commandPool->getLogicalDevice().getVkQueue(_queueType), _fence.getVkFence()),
              "Failed to submit single time command buffer.");
  CHECK_VKCMD(_fence.wait(), "Failed to wait for fence.");
}

}  // namespace graphics::vulkan
