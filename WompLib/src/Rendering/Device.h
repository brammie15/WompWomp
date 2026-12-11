#ifndef DEVICE_H
#define DEVICE_H

#include "Core/Window.h"

#include "Core/Profiling.h"

namespace womp {

    class Device {
    public:
        explicit Device(womp::Window& window);
        ~Device();

        vkb::Device& GetVkbDevice() { return m_device; }
        [[nodiscard]] VkDevice GetVkDevice() const { return m_device.device; }
        [[nodiscard]] VkPhysicalDevice GetPhysicalDevice() const { return m_physicalDevice.physical_device; }
        [[nodiscard]] VkQueue GetGraphicsQueue() const { return m_graphicsQueue; }

        [[nodiscard]] VkCommandPool getCommandPool() const { return m_commandPool; }
        [[nodiscard]] VmaAllocator getAllocator() const { return m_allocator; }
        [[nodiscard]] TracyVkCtx getTracyContext() const { return m_tracyContext; }

        [[nodiscard]] VkCommandBuffer beginSingleTimeCommands() const;

        void endSingleTimeCommands(VkCommandBuffer commandBuffer) const;

    private:
        void CreateDevice();
        void CreateVma();
        void CreateCommandPool();
        void CreateTracyContext();

        vkb::Instance m_instance{};
        vkb::Device m_device{};
        vkb::PhysicalDevice m_physicalDevice{};
        VkQueue m_graphicsQueue{};

        VkSurfaceKHR m_surface{};

        VmaAllocator m_allocator{};

        VkCommandPool m_commandPool{};

        TracyVkCtx m_tracyContext{};

        womp::Window& m_window;
    };
}

#endif //DEVICE_H
