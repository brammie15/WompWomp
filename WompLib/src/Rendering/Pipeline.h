#ifndef VPIPELINE_H
#define VPIPELINE_H

#include <cstdint>
#include <string>
#include <vector>

#include "Rendering/Device.h"

namespace womp {
    struct PipelineConfigInfo {
        std::string name;
        VkPipelineViewportStateCreateInfo viewportInfo{};
        VkPipelineInputAssemblyStateCreateInfo inputAssemblyInfo{};
        VkPipelineRasterizationStateCreateInfo rasterizationInfo{};
        VkPipelineMultisampleStateCreateInfo multisampleInfo{};
        VkPipelineColorBlendAttachmentState colorBlendAttachment{};
        std::vector<VkDynamicState> dynamicStateEnables{};

        std::vector<VkFormat> colorAttachments{};

        VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
    };

    class Pipeline {
    public:
        Pipeline(Device& device, const uint8_t* vertCode, size_t vertSize, const uint8_t* fragCode, size_t fragSize, const PipelineConfigInfo& configInfo);
        ~Pipeline();

        Pipeline(const Pipeline& other) = delete;
        Pipeline(Pipeline&& other) noexcept = delete;
        Pipeline& operator=(const Pipeline& other) = delete;
        Pipeline& operator=(Pipeline&& other) noexcept = delete;

        void bind(VkCommandBuffer buffer) const;

        static void DefaultPipelineConfigInfo(PipelineConfigInfo& configInfo);

    private:
        [[nodiscard]] VkShaderModule CreateShaderModule(const uint8_t* code, size_t size) const;

        Device& m_device;

        VkPipeline m_graphicsPipeline{VK_NULL_HANDLE};
        VkShaderModule m_vertShaderModule{VK_NULL_HANDLE};
        VkShaderModule m_fragShaderModule{VK_NULL_HANDLE};
    };
}

#endif //VPIPELINE_H
