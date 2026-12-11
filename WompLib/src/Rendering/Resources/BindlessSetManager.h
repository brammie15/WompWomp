#ifndef BINDLESSSETMANAGER_H
#define BINDLESSSETMANAGER_H

#include <cstdint>
#include <vector>

#include <VulkanLoader.h>

namespace womp {
    class BindlessSetManager {
    public:
        static constexpr std::uint32_t NearestSamplerId = 0;
        static constexpr std::uint32_t LinearSamplerId = 1;

        BindlessSetManager() = default;
        ~BindlessSetManager() = default;

        BindlessSetManager(const BindlessSetManager&) = delete;
        BindlessSetManager& operator=(const BindlessSetManager&) = delete;

        void init(VkDevice device, VkPhysicalDevice physicalDevice);
        void cleanup();

        [[nodiscard]] VkDescriptorSetLayout getDescSetLayout() const { return m_descSetLayout; }
        [[nodiscard]] const VkDescriptorSet& getDescSet() const { return m_descSet; }

        [[nodiscard]] std::uint32_t addImage(VkImageView imageView);

        void removeImage(std::uint32_t id);

        void setFallbackImage(VkImageView imageView) { m_fallbackView = imageView; }

    private:
        void writeImage(std::uint32_t id, VkImageView imageView) const;
        void writeSampler(std::uint32_t id, VkSampler sampler) const;
        void initDefaultSamplers();

        VkDevice m_device{VK_NULL_HANDLE};

        VkDescriptorPool m_descPool{VK_NULL_HANDLE};
        VkDescriptorSetLayout m_descSetLayout{VK_NULL_HANDLE};
        VkDescriptorSet m_descSet{VK_NULL_HANDLE};

        VkSampler m_nearestSampler{VK_NULL_HANDLE};
        VkSampler m_linearSampler{VK_NULL_HANDLE};

        std::uint32_t m_maxImages{0};
        std::uint32_t m_nextImageId{0};
        std::vector<std::uint32_t> m_freeImageIds{};
        VkImageView m_fallbackView{VK_NULL_HANDLE};
    };
}

#endif //BINDLESSSETMANAGER_H
