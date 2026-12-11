#ifndef IMAGE_H
#define IMAGE_H

#include <memory>
#include <string>

#include "ImageView.h"
#include "Rendering/Device.h"

namespace womp {
    class Image {
    public:
        Image(Device& device, VkExtent2D size, VkFormat format, const void* rgba8Pixels);

        Image(Device& device, const std::string& filename, VkFormat format);

        Image(Device& device, VkExtent2D size, VkFormat format, VkImage existingImage);

        ~Image();

        Image(const Image&) = delete;
        Image& operator=(const Image&) = delete;

        [[nodiscard]] bool isValid() const { return m_image != VK_NULL_HANDLE; }
        [[nodiscard]] VkImage getImage() const { return m_image; }
        [[nodiscard]] VkImageView GetImageView() const { return m_imageView->getHandle(); }
        [[nodiscard]] VkExtent2D GetExtent() const { return m_extent; }
        [[nodiscard]] VkImageLayout GetCurrentLayout() const { return m_imageLayout; }

        void TransitionImageLayout(VkCommandBuffer commandBuffer, VkImageLayout newLayout, VkPipelineStageFlags2 srcStageMask, VkPipelineStageFlags2 dstStageMask);

        void setName(const std::string& name) const;

    private:
        void createImage();
        void upload(const void* rgba8Pixels);

        Device& m_device;
        VkImage m_image{VK_NULL_HANDLE};
        VmaAllocation m_allocation{VK_NULL_HANDLE};

        VkExtent2D m_extent{};
        VkImageLayout m_imageLayout{VK_IMAGE_LAYOUT_UNDEFINED};
        VkFormat m_format{VK_FORMAT_UNDEFINED};

        std::unique_ptr<ImageView> m_imageView;

        bool m_isSwapchainImage{false};
    };
}

#endif //IMAGE_H
