#include "Rendering/Resources/BindlessSetManager.h"

#include <algorithm>
#include <array>
#include <stdexcept>

#include "Util.h"

namespace {
    constexpr std::uint32_t RequestedMaxImages = 16384;
    constexpr std::uint32_t MaxSamplers = 32;

    constexpr std::uint32_t TexturesBinding = 0;
    constexpr std::uint32_t SamplersBinding = 1;
}

void womp::BindlessSetManager::init(VkDevice device, VkPhysicalDevice physicalDevice) {
    m_device = device;

    {
        VkPhysicalDeviceVulkan12Properties props12{
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_PROPERTIES,
        };
        VkPhysicalDeviceProperties2 props{
            .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2,
            .pNext = &props12,
        };
        vkGetPhysicalDeviceProperties2(physicalDevice, &props);

        m_maxImages = std::min({
            RequestedMaxImages,
            props12.maxDescriptorSetUpdateAfterBindSampledImages,
            props12.maxPerStageDescriptorUpdateAfterBindSampledImages,
        });

        std::printf("Max Images: %i", m_maxImages);

        if (m_maxImages == 0) {
            throw std::runtime_error("Device supports no update-after-bind sampled images");
        }
    }

    {
        const auto poolSizes = std::array<VkDescriptorPoolSize, 2>{{
            {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, m_maxImages},
            {VK_DESCRIPTOR_TYPE_SAMPLER, MaxSamplers},
        }};

        const auto poolInfo = VkDescriptorPoolCreateInfo{
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
            .flags = VK_DESCRIPTOR_POOL_CREATE_UPDATE_AFTER_BIND_BIT,
            .maxSets = 1,
            .poolSizeCount = static_cast<std::uint32_t>(poolSizes.size()),
            .pPoolSizes = poolSizes.data(),
        };
        VK_CHECK(vkCreateDescriptorPool(m_device, &poolInfo, nullptr, &m_descPool));
    }

    {
        const auto bindings = std::array<VkDescriptorSetLayoutBinding, 2>{{
            {
                .binding = TexturesBinding,
                .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
                .descriptorCount = m_maxImages,
                .stageFlags = VK_SHADER_STAGE_ALL,
            },
            {
                .binding = SamplersBinding,
                .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER,
                .descriptorCount = MaxSamplers,
                .stageFlags = VK_SHADER_STAGE_ALL,
            },
        }};

        constexpr VkDescriptorBindingFlags bindlessFlags =
            VK_DESCRIPTOR_BINDING_PARTIALLY_BOUND_BIT |
            VK_DESCRIPTOR_BINDING_UPDATE_AFTER_BIND_BIT |
            VK_DESCRIPTOR_BINDING_UPDATE_UNUSED_WHILE_PENDING_BIT;
        const auto bindingFlags = std::array{bindlessFlags, bindlessFlags};

        const auto flagInfo = VkDescriptorSetLayoutBindingFlagsCreateInfo{
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_BINDING_FLAGS_CREATE_INFO,
            .bindingCount = static_cast<std::uint32_t>(bindingFlags.size()),
            .pBindingFlags = bindingFlags.data(),
        };

        const auto info = VkDescriptorSetLayoutCreateInfo{
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
            .pNext = &flagInfo,
            .flags = VK_DESCRIPTOR_SET_LAYOUT_CREATE_UPDATE_AFTER_BIND_POOL_BIT,
            .bindingCount = static_cast<std::uint32_t>(bindings.size()),
            .pBindings = bindings.data(),
        };
        VK_CHECK(vkCreateDescriptorSetLayout(m_device, &info, nullptr, &m_descSetLayout));
    }

    {
        const auto allocInfo = VkDescriptorSetAllocateInfo{
            .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
            .descriptorPool = m_descPool,
            .descriptorSetCount = 1,
            .pSetLayouts = &m_descSetLayout,
        };
        VK_CHECK(vkAllocateDescriptorSets(m_device, &allocInfo, &m_descSet));
    }

    initDefaultSamplers();
}

void womp::BindlessSetManager::initDefaultSamplers() {
    const auto nearestInfo = VkSamplerCreateInfo{
        .sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
        .magFilter = VK_FILTER_NEAREST,
        .minFilter = VK_FILTER_NEAREST,
        .mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST,
        .addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT,
        .maxLod = VK_LOD_CLAMP_NONE,
    };
    VK_CHECK(vkCreateSampler(m_device, &nearestInfo, nullptr, &m_nearestSampler));
    writeSampler(NearestSamplerId, m_nearestSampler);

    auto linearInfo = nearestInfo;
    linearInfo.magFilter = VK_FILTER_LINEAR;
    linearInfo.minFilter = VK_FILTER_LINEAR;
    linearInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
    VK_CHECK(vkCreateSampler(m_device, &linearInfo, nullptr, &m_linearSampler));
    writeSampler(LinearSamplerId, m_linearSampler);
}

void womp::BindlessSetManager::cleanup() {
    if (m_device == VK_NULL_HANDLE) {
        return;
    }
    vkDestroySampler(m_device, m_nearestSampler, nullptr);
    vkDestroySampler(m_device, m_linearSampler, nullptr);
    vkDestroyDescriptorSetLayout(m_device, m_descSetLayout, nullptr);
    vkDestroyDescriptorPool(m_device, m_descPool, nullptr); // frees the set too

    m_nearestSampler = VK_NULL_HANDLE;
    m_linearSampler = VK_NULL_HANDLE;
    m_descSetLayout = VK_NULL_HANDLE;
    m_descPool = VK_NULL_HANDLE;
    m_descSet = VK_NULL_HANDLE;
    m_freeImageIds.clear();
    m_nextImageId = 0;
    m_device = VK_NULL_HANDLE;
}

std::uint32_t womp::BindlessSetManager::addImage(VkImageView imageView) {
    std::uint32_t id;
    if (!m_freeImageIds.empty()) {
        id = m_freeImageIds.back();
        m_freeImageIds.pop_back();
    } else {
        if (m_nextImageId >= m_maxImages) {
            throw std::out_of_range("Bindless image descriptor capacity exceeded");
        }
        id = m_nextImageId++;
    }
    writeImage(id, imageView);
    return id;
}

void womp::BindlessSetManager::removeImage(std::uint32_t id) {
    if (m_fallbackView != VK_NULL_HANDLE) {
        writeImage(id, m_fallbackView);
    }
    m_freeImageIds.push_back(id);
}

void womp::BindlessSetManager::writeImage(std::uint32_t id, VkImageView imageView) const {
    const auto imageInfo = VkDescriptorImageInfo{
        .imageView = imageView,
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
    };
    const auto writeSet = VkWriteDescriptorSet{
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet = m_descSet,
        .dstBinding = TexturesBinding,
        .dstArrayElement = id,
        .descriptorCount = 1,
        .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE,
        .pImageInfo = &imageInfo,
    };
    vkUpdateDescriptorSets(m_device, 1, &writeSet, 0, nullptr);
}

void womp::BindlessSetManager::writeSampler(std::uint32_t id, VkSampler sampler) const {
    const auto imageInfo = VkDescriptorImageInfo{.sampler = sampler};
    const auto writeSet = VkWriteDescriptorSet{
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .dstSet = m_descSet,
        .dstBinding = SamplersBinding,
        .dstArrayElement = id,
        .descriptorCount = 1,
        .descriptorType = VK_DESCRIPTOR_TYPE_SAMPLER,
        .pImageInfo = &imageInfo,
    };
    vkUpdateDescriptorSets(m_device, 1, &writeSet, 0, nullptr);
}
