#ifndef DEBUGLABEL_H
#define DEBUGLABEL_H

#include <mutex>
#include <string>

#include <VulkanLoader.h>

#if __has_include(<glm/glm.hpp>)
#include <glm/glm.hpp>
#else
#include <glm.hpp>
#endif

#include "Device.h"

class DebugLabel {
public:
    static void Init(womp::Device* device);

    static bool IsAvailable();

    class ScopedCmdLabel {
    public:
        ScopedCmdLabel(VkCommandBuffer cmdBuffer, const std::string& name, const glm::vec4& color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));

        ~ScopedCmdLabel();

        ScopedCmdLabel(const ScopedCmdLabel&) = delete;
        ScopedCmdLabel& operator=(const ScopedCmdLabel&) = delete;


    private:
        VkCommandBuffer cmdBuffer;
    };

    static void BeginCmdLabel(VkCommandBuffer cmdBuffer, const std::string& name, glm::vec4 color);

    static void EndCmdLabel(VkCommandBuffer cmdBuffer);

    static void SetObjectName(uint64_t objectHandle, VkObjectType objectType, const std::string& name);

    static void NameBuffer(VkBuffer buffer, const std::string& name);

    static void NameImage(VkImage image, const std::string& name);

    static void NameCommandBuffer(VkCommandBuffer cmdBuffer, const std::string& name);

    static void NameAllocation(VmaAllocation vma_allocation, const std::string& name);

private:
    static inline PFN_vkCmdBeginDebugUtilsLabelEXT vkCmdBeginDebugUtilsLabelEXT = nullptr;
    static inline PFN_vkCmdEndDebugUtilsLabelEXT vkCmdEndDebugUtilsLabelEXT = nullptr;
    static inline PFN_vkSetDebugUtilsObjectNameEXT vkSetDebugUtilsObjectNameEXT = nullptr;
    static inline womp::Device* s_device = nullptr;
    static inline std::once_flag initFlag;
};



#endif //DEBUGLABEL_H
