#include "Renderer.h"

#include <stdexcept>
#include <string>

#include "DebugLabel.h"
#include "Core/Profiling.h"

womp::Renderer::Renderer(Window& windowRef, bool vsync) : m_window{windowRef}, m_vsync{vsync} {
    m_device = std::make_unique<Device>(windowRef);
    const VkExtent2D extent{static_cast<uint32_t>(m_window.getWidth()), static_cast<uint32_t>(m_window.getHeight())};
    m_swapChain = std::make_unique<Swapchain>(*m_device, extent, m_vsync);
    createCommandBuffers();
}

womp::Renderer::~Renderer() {
    freeCommandBuffers();
    m_swapChain.reset();
    m_device.reset();
}

VkCommandBuffer womp::Renderer::BeginFrame() {
    ZoneScopedN("Renderer::BeginFrame");
    assert(!m_isFrameStarted && "BeginFrame called while a frame is already in progress");

    if (m_swapchainDirty) {
        recreateSwapChain();
    }

    const auto result = m_swapChain->acquireNextImage(&m_currentImageIndex);
    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        recreateSwapChain();
        return VK_NULL_HANDLE;
    }
    if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
        throw std::runtime_error("failed to acquire swap chain image!");
    }

    m_isFrameStarted = true;

    const VkCommandBuffer commandBuffer = getCurrentCommandBuffer();
    const VkCommandBufferBeginInfo beginInfo{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
    };
    if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
        throw std::runtime_error("failed to begin recording command buffer!");
    }
    return commandBuffer;
}

void womp::Renderer::endFrame() {
    ZoneScopedN("Renderer::endFrame");
    assert(m_isFrameStarted && "Can't call endFrame while frame is not in progress");

    const VkCommandBuffer commandBuffer = getCurrentCommandBuffer();
    if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS) {
        throw std::runtime_error("failed to record command buffer!");
    }

    const auto result = m_swapChain->submitCommandBuffers(&commandBuffer, &m_currentImageIndex);
    m_isFrameStarted = false;
    m_currentFrameIndex = (m_currentFrameIndex + 1) % Swapchain::MAX_FRAMES_IN_FLIGHT;

    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || m_window.wasResized()) {
        m_window.resetResizeFlag();
        recreateSwapChain();
    } else if (result != VK_SUCCESS) {
        throw std::runtime_error("failed to present swap chain image!");
    }
}

void womp::Renderer::beginSwapChainRenderPass(VkCommandBuffer commandBuffer) const {
    assert(m_isFrameStarted && "Can't call beginSwapChainRenderPass if frame is not in progress");
    assert(commandBuffer == getCurrentCommandBuffer() && "Can't begin render pass on command buffer from a different frame");

    Image& image = getCurrentImage();
    image.TransitionImageLayout(commandBuffer, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT);

    const VkExtent2D extent = m_swapChain->GetSwapChainExtent();
    const VkRenderingAttachmentInfo colorAttachment{
        .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView = image.GetImageView(),
        .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .clearValue = {.color = {{0.01f, 0.01f, 0.01f, 1.0f}}},
    };
    const VkRenderingInfo renderInfo{
        .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
        .renderArea = {{0, 0}, extent},
        .layerCount = 1,
        .colorAttachmentCount = 1,
        .pColorAttachments = &colorAttachment,
    };

    DebugLabel::BeginCmdLabel(commandBuffer, "RenderPass", {1.f, 1.0f, 0.0f, 1.0f});
    vkCmdBeginRendering(commandBuffer, &renderInfo);

    const VkViewport viewport{
        .x = 0.0f,
        .y = 0.0f,
        .width = static_cast<float>(extent.width),
        .height = static_cast<float>(extent.height),
        .minDepth = 0.0f,
        .maxDepth = 1.0f,
    };
    const VkRect2D scissor{{0, 0}, extent};
    vkCmdSetViewport(commandBuffer, 0, 1, &viewport);
    vkCmdSetScissor(commandBuffer, 0, 1, &scissor);
}

void womp::Renderer::endSwapChainRenderPass(VkCommandBuffer commandBuffer) const {
    assert(m_isFrameStarted && "Can't call endSwapChainRenderPass if frame is not in progress");
    assert(commandBuffer == getCurrentCommandBuffer() && "Can't end render pass on command buffer from a different frame");

    vkCmdEndRendering(commandBuffer);

    getCurrentImage().TransitionImageLayout(commandBuffer, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
        VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_2_NONE);

    DebugLabel::EndCmdLabel(commandBuffer);
}

void womp::Renderer::createCommandBuffers() {
    m_commandBuffers.resize(Swapchain::MAX_FRAMES_IN_FLIGHT);

    const VkCommandBufferAllocateInfo allocInfo{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = m_device->getCommandPool(),
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = static_cast<uint32_t>(m_commandBuffers.size()),
    };
    if (vkAllocateCommandBuffers(m_device->GetVkDevice(), &allocInfo, m_commandBuffers.data()) != VK_SUCCESS) {
        throw std::runtime_error("failed to allocate command buffers!");
    }

    for (size_t index = 0; index < m_commandBuffers.size(); ++index) {
        DebugLabel::NameCommandBuffer(m_commandBuffers[index], "CommandBuffer: " + std::to_string(index));
    }
}

void womp::Renderer::freeCommandBuffers() {
    vkFreeCommandBuffers(m_device->GetVkDevice(), m_device->getCommandPool(),
                         static_cast<uint32_t>(m_commandBuffers.size()), m_commandBuffers.data());
    m_commandBuffers.clear();
}

void womp::Renderer::recreateSwapChain() {
    ZoneScopedN("Renderer::recreateSwapChain");
    int width = m_window.getWidth();
    int height = m_window.getHeight();
    while (width == 0 || height == 0) {
        glfwWaitEvents();
        width = m_window.getWidth();
        height = m_window.getHeight();
    }

    vkDeviceWaitIdle(m_device->GetVkDevice());
    m_swapChain = std::make_unique<Swapchain>(*m_device,
        VkExtent2D{static_cast<uint32_t>(width), static_cast<uint32_t>(height)}, m_vsync, m_swapChain.get());
    m_swapchainDirty = false;
}

void womp::Renderer::setVSync(bool enabled) {
    if (enabled != m_vsync) {
        m_vsync = enabled;
        m_swapchainDirty = true;
    }
}
