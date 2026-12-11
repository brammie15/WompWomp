#ifndef SWAPCHAIN_H
#define SWAPCHAIN_H

#include <memory>
#include <vector>
#include "Device.h"
#include "Resources/Image.h"

#include <VulkanLoader.h>

namespace womp {
    class Swapchain {
    public:
        static constexpr int MAX_FRAMES_IN_FLIGHT = 2;

        // vsync: FIFO (wait for the monitor's refresh). Off: MAILBOX (uncapped, no tearing),
        // else IMMEDIATE (uncapped, may tear), else FIFO, which every driver supports.
        Swapchain(Device& deviceRef, VkExtent2D windowExtent, bool vsync, Swapchain* previous = nullptr);
        ~Swapchain();

        Swapchain(const Swapchain&) = delete;
        Swapchain& operator=(const Swapchain&) = delete;

        [[nodiscard]] VkExtent2D GetSwapChainExtent() const { return m_swapchain.extent; }
        [[nodiscard]] size_t imageCount() const { return m_swapchain.image_count; }
        [[nodiscard]] VkFormat GetSwapChainImageFormat() const { return m_swapchain.image_format; }
        [[nodiscard]] uint32_t GetWidth() const { return m_swapchain.extent.width; }
        [[nodiscard]] uint32_t GetHeight() const { return m_swapchain.extent.height; }
        // What the driver actually gave us, may differ from what was asked for
        [[nodiscard]] VkPresentModeKHR GetPresentMode() const { return m_swapchain.present_mode; }

        [[nodiscard]] VkImageView GetImageView(int index) const {
            return m_swapChainImages[index]->GetImageView();
        }
        [[nodiscard]] Image& GetImage(int index) const;

        VkResult acquireNextImage(uint32_t* imageIndex);
        VkResult submitCommandBuffers(const VkCommandBuffer* buffers, const uint32_t* imageIndex);

    private:
        void createSyncObjects();

        Device& m_device;
        vkb::Swapchain m_swapchain;

        std::vector<std::unique_ptr<Image>> m_swapChainImages{};

        // Per frame in flight
        std::vector<VkSemaphore> m_imageAvailableSemaphores{};
        std::vector<VkFence> m_inFlightFences{};
        // Per swapchain image
        std::vector<VkSemaphore> m_renderFinishedSemaphores{};
        size_t m_currentFrame{0};
    };
}

#endif // SWAPCHAIN_H
