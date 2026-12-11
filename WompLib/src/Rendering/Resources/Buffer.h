#ifndef VBUFFER_H
#define VBUFFER_H

#include <string>

#include "Rendering/Device.h"

namespace womp {
    class Image;

    class Buffer {
    public:
        Buffer(Device& deviceRef, VkDeviceSize size, VkBufferUsageFlags usageFlags);
        ~Buffer();

        Buffer(const Buffer&) = delete;
        Buffer& operator=(const Buffer&) = delete;

        void copyTo(const void* data, VkDeviceSize size) const;

        void copyToImage(VkCommandBuffer commandBuffer, const Image& dstImage) const;

        [[nodiscard]] VkBuffer getBuffer() const { return m_buffer; }
        [[nodiscard]] VkDeviceSize GetSize() const { return m_size; }

        void SetName(const std::string& name) const;

    private:
        Device& m_device;
        VkBuffer m_buffer = VK_NULL_HANDLE;
        VmaAllocation m_allocation = VK_NULL_HANDLE;
        VkDeviceSize m_size = 0;
    };
}

#endif //VBUFFER_H
