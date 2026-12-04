#ifndef RENDERER_H
#define RENDERER_H

#include <cassert>
#include <memory>
#include <vector>

#include "Device.h"
#include "Swapchain.h"
#include "../Core/Window.h"

namespace womp {
    class Renderer {
    public:
        explicit Renderer(Window& windowRef);
        ~Renderer();

        Renderer(const Renderer&) = delete;
        Renderer& operator=(const Renderer&) = delete;

        [[nodiscard]] Device& getDevice() const { return *m_device; }
        [[nodiscard]] Swapchain& getSwapchain() const { return *m_swapChain; }

        [[nodiscard]] int getFrameIndex() const {
            assert(m_isFrameStarted && "Cannot get frame index when frame not in progress");
            return m_currentFrameIndex;
        }

        // Returns VK_NULL_HANDLE when the swapchain had to be recreated, skip the frame then
        VkCommandBuffer BeginFrame();
        void endFrame();

        // Clears the swapchain image and starts dynamic rendering into it
        void beginSwapChainRenderPass(VkCommandBuffer commandBuffer) const;
        void endSwapChainRenderPass(VkCommandBuffer commandBuffer) const;

    private:
        [[nodiscard]] VkCommandBuffer getCurrentCommandBuffer() const { return m_commandBuffers[m_currentFrameIndex]; }
        [[nodiscard]] Image& getCurrentImage() const { return m_swapChain->GetImage(static_cast<int>(m_currentImageIndex)); }

        void createCommandBuffers();
        void freeCommandBuffers();
        void recreateSwapChain();

        Window& m_window;

        std::unique_ptr<Device> m_device;
        std::unique_ptr<Swapchain> m_swapChain;
        std::vector<VkCommandBuffer> m_commandBuffers;

        uint32_t m_currentImageIndex{};
        int m_currentFrameIndex{0};
        bool m_isFrameStarted{false};
    };
}

#endif //RENDERER_H
