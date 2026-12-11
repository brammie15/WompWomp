#include "Image.h"

#define STB_IMAGE_IMPLEMENTATION
#include <filesystem>
#include <iostream>

#include "Buffer.h"
#include "Rendering/DebugLabel.h"
#include "Rendering/stb_image.h"

womp::Image::Image(Device& device, VkExtent2D size, VkFormat format, const void* rgba8Pixels)
    : m_device(device), m_extent{size}, m_format{format}
{
    createImage();
    upload(rgba8Pixels);
}

womp::Image::Image(Device& device, const std::string& filename, VkFormat format)
    : m_device(device), m_format{format}
{
    if (!std::filesystem::exists(filename))
    {
        std::cerr << "Texture file does not exist: " << filename << std::endl;
        return;
    }

    int texWidth, texHeight, texChannels;
    stbi_uc* pixels = stbi_load(filename.c_str(), &texWidth, &texHeight, &texChannels, STBI_rgb_alpha);
    if (!pixels)
    {
        std::cerr << "Failed to load texture image: " << filename << std::endl;
        pixels = stbi_load("resources/TextureNotFound.png", &texWidth, &texHeight, &texChannels, STBI_rgb_alpha);
        if (!pixels)
        {
            return;
        }
    }
    m_extent = VkExtent2D{static_cast<uint32_t>(texWidth), static_cast<uint32_t>(texHeight)};

    createImage();
    upload(pixels);
    stbi_image_free(pixels);

    setName(filename);
}

womp::Image::Image(Device& device, VkExtent2D size, VkFormat format, VkImage existingImage)
    : m_device{device}, m_image(existingImage), m_extent{size}, m_format{format}, m_isSwapchainImage{true}
{
    assert(existingImage != VK_NULL_HANDLE && "Swapchain image is null!");
    m_imageView = std::make_unique<ImageView>(m_device, m_image, m_format, VK_IMAGE_ASPECT_COLOR_BIT, 1);
}

womp::Image::~Image()
{
    m_imageView.reset();
    if (!m_isSwapchainImage && m_image != VK_NULL_HANDLE)
    {
        vmaDestroyImage(m_device.getAllocator(), m_image, m_allocation);
    }
}

void womp::Image::TransitionImageLayout(VkCommandBuffer commandBuffer, VkImageLayout newLayout,
                                        VkPipelineStageFlags2 srcStageMask, VkPipelineStageFlags2 dstStageMask)
{
    const VkImageMemoryBarrier2 barrier{
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
        .srcStageMask = srcStageMask,
        .srcAccessMask = VK_ACCESS_2_MEMORY_WRITE_BIT,
        .dstStageMask = dstStageMask,
        .dstAccessMask = VK_ACCESS_2_MEMORY_READ_BIT | VK_ACCESS_2_MEMORY_WRITE_BIT,
        .oldLayout = m_imageLayout,
        .newLayout = newLayout,
        .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
        .image = m_image,
        .subresourceRange = {
            .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
            .baseMipLevel = 0,
            .levelCount = 1,
            .baseArrayLayer = 0,
            .layerCount = 1,
        },
    };
    const VkDependencyInfo dependency{
        .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
        .imageMemoryBarrierCount = 1,
        .pImageMemoryBarriers = &barrier,
    };
    vkCmdPipelineBarrier2(commandBuffer, &dependency);

    m_imageLayout = newLayout;
}

void womp::Image::setName(const std::string& name) const
{
    DebugLabel::NameImage(m_image, name);
}

void womp::Image::createImage()
{
    const VkImageCreateInfo imageInfo{
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = m_format,
        .extent = {m_extent.width, m_extent.height, 1},
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    const VmaAllocationCreateInfo allocInfo{
        .usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE,
    };

    if (vmaCreateImage(m_device.getAllocator(), &imageInfo, &allocInfo, &m_image, &m_allocation, nullptr) != VK_SUCCESS)
    {
        throw std::runtime_error("Failed to create image with VMA!");
    }

    m_imageView = std::make_unique<ImageView>(m_device, m_image, m_format, VK_IMAGE_ASPECT_COLOR_BIT, 1);
}

void womp::Image::upload(const void* rgba8Pixels)
{
    const VkDeviceSize byteSize = static_cast<VkDeviceSize>(m_extent.width) * m_extent.height * 4;

    const Buffer stagingBuffer(m_device, byteSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
    stagingBuffer.copyTo(rgba8Pixels, byteSize);

    const VkCommandBuffer cmd = m_device.beginSingleTimeCommands();
    TransitionImageLayout(cmd, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                          VK_PIPELINE_STAGE_2_NONE, VK_PIPELINE_STAGE_2_COPY_BIT);
    stagingBuffer.copyToImage(cmd, *this);
    TransitionImageLayout(cmd, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                          VK_PIPELINE_STAGE_2_COPY_BIT, VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT);
    m_device.endSingleTimeCommands(cmd);
}
