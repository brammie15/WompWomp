#include "Buffer.h"

#include <stdexcept>

#include "Image.h"
#include "Rendering/DebugLabel.h"

namespace womp {
    Buffer::Buffer(Device& deviceRef, VkDeviceSize size, VkBufferUsageFlags usageFlags)
        : m_device{deviceRef}, m_size{size} {
        const VkBufferCreateInfo bufferInfo{
            .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
            .size = size,
            .usage = usageFlags,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        };
        const VmaAllocationCreateInfo allocationInfo{
            .flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT,
            .usage = VMA_MEMORY_USAGE_AUTO,
        };

        if (vmaCreateBuffer(m_device.getAllocator(), &bufferInfo, &allocationInfo, &m_buffer, &m_allocation, nullptr) != VK_SUCCESS) {
            throw std::runtime_error("failed to create buffer!");
        }
    }

    Buffer::~Buffer() {
        vmaDestroyBuffer(m_device.getAllocator(), m_buffer, m_allocation);
    }

    void Buffer::copyTo(const void* data, VkDeviceSize size) const {
        // memcpy into the mapping plus a flush when the memory isn't coherent
        vmaCopyMemoryToAllocation(m_device.getAllocator(), data, m_allocation, 0, size);
    }

    void Buffer::copyToImage(VkCommandBuffer commandBuffer, const Image& dstImage) const {
        const VkExtent2D extent = dstImage.GetExtent();
        const VkBufferImageCopy region{
            .bufferOffset = 0,
            .bufferRowLength = 0,
            .bufferImageHeight = 0,
            .imageSubresource = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .mipLevel = 0,
                .baseArrayLayer = 0,
                .layerCount = 1,
            },
            .imageOffset = {0, 0, 0},
            .imageExtent = {extent.width, extent.height, 1},
        };
        vkCmdCopyBufferToImage(commandBuffer, m_buffer, dstImage.getImage(), VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
    }

    void Buffer::SetName(const std::string& name) const {
        DebugLabel::NameBuffer(m_buffer, name);
        DebugLabel::NameAllocation(m_allocation, name);
    }
}
