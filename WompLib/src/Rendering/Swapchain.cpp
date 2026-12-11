#include "Swapchain.h"

#include <cassert>
#include <limits>
#include <stdexcept>

#include "Core/Profiling.h"

namespace womp {
    Swapchain::Swapchain(Device& deviceRef, VkExtent2D windowExtent, bool vsync, Swapchain* previous)
        : m_device(deviceRef) {

        vkb::SwapchainBuilder builder{m_device.GetVkbDevice()};
        builder
            .set_desired_extent(windowExtent.width, windowExtent.height)
            .set_desired_format(VkSurfaceFormatKHR{VK_FORMAT_B8G8R8A8_SRGB, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR})
            .add_image_usage_flags(VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT);

        if (vsync) {
            builder.set_desired_present_mode(VK_PRESENT_MODE_FIFO_KHR);
        } else {
            builder.set_desired_present_mode(VK_PRESENT_MODE_MAILBOX_KHR)
                   .add_fallback_present_mode(VK_PRESENT_MODE_IMMEDIATE_KHR)
                   .add_fallback_present_mode(VK_PRESENT_MODE_FIFO_KHR);
        }

        if (previous && previous->m_swapchain != VK_NULL_HANDLE) {
            builder.set_old_swapchain(previous->m_swapchain);
        }

        auto swapchainRet = builder.build();
        if (!swapchainRet) {
            throw std::runtime_error("Failed to create swapchain: " + swapchainRet.error().message());
        }
        m_swapchain = swapchainRet.value();

        for (const VkImage image : m_swapchain.get_images().value()) {
            m_swapChainImages.push_back(std::make_unique<Image>(
                m_device, m_swapchain.extent, m_swapchain.image_format, image));
        }

        createSyncObjects();
    }

    Swapchain::~Swapchain() {
        m_swapChainImages.clear();

        const VkDevice device = m_device.GetVkDevice();
        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            vkDestroySemaphore(device, m_imageAvailableSemaphores[i], nullptr);
            vkDestroyFence(device, m_inFlightFences[i], nullptr);
        }
        for (const VkSemaphore semaphore : m_renderFinishedSemaphores) {
            vkDestroySemaphore(device, semaphore, nullptr);
        }

        vkb::destroy_swapchain(m_swapchain);
    }

    Image& Swapchain::GetImage(int index) const {
        assert(index < static_cast<int>(m_swapChainImages.size()) && "Image index out of range");
        return *m_swapChainImages[index];
    }

    VkResult Swapchain::acquireNextImage(uint32_t* imageIndex) {
        {
            ZoneScopedNC("Wait for frame fence", tracy::Color::Red);
            vkWaitForFences(m_device.GetVkDevice(), 1, &m_inFlightFences[m_currentFrame], VK_TRUE,
                            std::numeric_limits<uint64_t>::max());
        }

        ZoneScopedN("Acquire swapchain image");
        return vkAcquireNextImageKHR(
            m_device.GetVkDevice(),
            m_swapchain,
            std::numeric_limits<uint64_t>::max(),
            m_imageAvailableSemaphores[m_currentFrame],
            VK_NULL_HANDLE,
            imageIndex);
    }

    VkResult Swapchain::submitCommandBuffers(const VkCommandBuffer* buffers, const uint32_t* imageIndex) {
        const VkSemaphoreSubmitInfo waitInfo{
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
            .semaphore = m_imageAvailableSemaphores[m_currentFrame],
            .stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
        };
        const VkSemaphore renderFinished = m_renderFinishedSemaphores[*imageIndex];
        const VkSemaphoreSubmitInfo signalInfo{
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_SUBMIT_INFO,
            .semaphore = renderFinished,
            .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
        };
        const VkCommandBufferSubmitInfo cmdInfo{
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
            .commandBuffer = *buffers,
        };
        const VkSubmitInfo2 submitInfo{
            .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
            .waitSemaphoreInfoCount = 1,
            .pWaitSemaphoreInfos = &waitInfo,
            .commandBufferInfoCount = 1,
            .pCommandBufferInfos = &cmdInfo,
            .signalSemaphoreInfoCount = 1,
            .pSignalSemaphoreInfos = &signalInfo,
        };

        const VkQueue graphicsQueue = m_device.GetGraphicsQueue();

        vkResetFences(m_device.GetVkDevice(), 1, &m_inFlightFences[m_currentFrame]);
        ZoneScopedN("Submit + present");
        if (vkQueueSubmit2(graphicsQueue, 1, &submitInfo, m_inFlightFences[m_currentFrame]) != VK_SUCCESS) {
            throw std::runtime_error("failed to submit draw command buffer!");
        }

        const VkPresentInfoKHR presentInfo{
            .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = &renderFinished,
            .swapchainCount = 1,
            .pSwapchains = &m_swapchain.swapchain,
            .pImageIndices = imageIndex,
        };
        const VkResult result = vkQueuePresentKHR(graphicsQueue, &presentInfo);

        m_currentFrame = (m_currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
        return result;
    }

    void Swapchain::createSyncObjects() {
        const VkDevice device = m_device.GetVkDevice();
        const VkSemaphoreCreateInfo semaphoreInfo{.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO};
        const VkFenceCreateInfo fenceInfo{
            .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
            .flags = VK_FENCE_CREATE_SIGNALED_BIT,
        };

        m_imageAvailableSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
        m_inFlightFences.resize(MAX_FRAMES_IN_FLIGHT);
        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            if (vkCreateSemaphore(device, &semaphoreInfo, nullptr, &m_imageAvailableSemaphores[i]) != VK_SUCCESS ||
                vkCreateFence(device, &fenceInfo, nullptr, &m_inFlightFences[i]) != VK_SUCCESS) {
                throw std::runtime_error("failed to create per-frame sync objects!");
            }
        }

        m_renderFinishedSemaphores.resize(imageCount());
        for (auto& semaphore : m_renderFinishedSemaphores) {
            if (vkCreateSemaphore(device, &semaphoreInfo, nullptr, &semaphore) != VK_SUCCESS) {
                throw std::runtime_error("failed to create per-image render-finished semaphore!");
            }
        }
    }
}
