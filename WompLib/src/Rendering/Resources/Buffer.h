#ifndef VBUFFER_H
#define VBUFFER_H

#include <memory>

#include "Rendering/Device.h"

namespace womp {
    class Image;

    class Buffer {
    public:
        explicit Buffer(Device& deviceRef, VkDeviceSize size, VkBufferUsageFlags usageFlags, VmaMemoryUsage memoryUsage, bool mappable = false);
        ~Buffer();

        VkResult map(VkDeviceSize size = VK_WHOLE_SIZE, VkDeviceSize offset = 0);
        void unmap();

        void copyTo(const void* data, VkDeviceSize size) const;
        [[nodiscard]] VkDescriptorBufferInfo descriptorInfo(VkDeviceSize size = VK_WHOLE_SIZE, VkDeviceSize offset = 0) const;

        void flush() const;

        [[nodiscard]] VkBuffer getBuffer() const { return m_buffer; }
        [[nodiscard]] VmaAllocation getAllocation() const { return m_allocation; }
        [[nodiscard]] void* GetRawData() const { return m_data; }
        [[nodiscard]] VmaAllocationInfo GetAllocationInfo() const { return m_allocationInfo; }
        [[nodiscard]] size_t GetSize() const { return m_size; }
        [[nodiscard]] bool isMapped() const { return m_data != nullptr; }

        void copyToBuffer(Buffer* dstBuffer, uint32_t size);
        void copyToImage(Image& dstImage, VkExtent2D size) const;
        void copyToImage(VkCommandBuffer commandBuffer, Image& dstImage, VkExtent2D size) const;

        void SetName(const std::string& name) const;

    private:
        void createBuffer(VkDeviceSize size, VkBufferUsageFlags usageFlags, VmaMemoryUsage memoryUsage, bool mappable);

        Device& m_device;
        VkBuffer m_buffer = VK_NULL_HANDLE;
        VmaAllocation m_allocation = VK_NULL_HANDLE;
        VmaAllocationInfo m_allocationInfo{};

        bool m_mappedViaCreateFlag = false;
        void* m_data = nullptr;
        VkDeviceSize m_size = 0;
    };
}

#endif //VBUFFER_H
