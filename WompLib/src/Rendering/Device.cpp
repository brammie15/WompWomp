#include "Device.h"

#include <iostream>

#include <VulkanLoader.h>

#include "DebugLabel.h"
#include "Util.h"

#include <fstream>

womp::Device::Device(womp::Window& window) : m_window(window) {
    CreateDevice();
    CreateVma();
    CreateCommandPool();
    CreateTracyContext();
}

womp::Device::~Device() {
    if (m_tracyContext) {
        TracyVkDestroy(m_tracyContext);
        m_tracyContext = nullptr;
    }

    char* statsString;
    vmaBuildStatsString(m_allocator, &statsString, VK_TRUE);  // VK_TRUE = detailed

    std::ofstream outFile("vma_stats.txt");
    if (outFile.is_open()) {
        outFile << "=== VMA STATS ===\n" << statsString;
        outFile.close();
    } else {
        std::cerr << "Failed to open vma_stats.txt for writing.\n";
    }

    vmaFreeStatsString(m_allocator, statsString);

    vmaDestroyAllocator(m_allocator); //Thanks thalia <3
    vkDestroyCommandPool(m_device, m_commandPool, nullptr);

    vkb::destroy_surface(m_instance, m_surface);
    vkb::destroy_device(m_device);
    vkb::destroy_instance(m_instance);
}

VkCommandBuffer womp::Device::beginSingleTimeCommands() const {
    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandPool = m_commandPool;
    allocInfo.commandBufferCount = 1;

    VkCommandBuffer commandBuffer;
    vkAllocateCommandBuffers(m_device, &allocInfo, &commandBuffer);

    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    vkBeginCommandBuffer(commandBuffer, &beginInfo);
    return commandBuffer;
}

void womp::Device::endSingleTimeCommands(VkCommandBuffer commandBuffer) const {
    vkEndCommandBuffer(commandBuffer);

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &commandBuffer;

    vkQueueSubmit(m_graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(m_graphicsQueue);

    vkFreeCommandBuffers(m_device, m_commandPool, 1, &commandBuffer);
}

void womp::Device::CreateDevice() {
    VK_CHECK(volkInitialize());

    vkb::InstanceBuilder builder;
    auto inst_ret = builder
    .set_app_name("Dingus")
    .request_validation_layers()
    .use_default_debug_messenger()
    .require_api_version(1,3)
    .set_minimum_instance_version(1, 3)
    .build();

    if (!inst_ret) {
        std::cerr << "Failed to create Vulkan instance: " << inst_ret.error().message() << std::endl;
    }

    m_instance = inst_ret.value();

    volkLoadInstance(m_instance);

    m_surface = m_window.createVulkanSurface(m_instance.instance);

    constexpr auto features12 = VkPhysicalDeviceVulkan12Features{
        .descriptorIndexing = true,
        .shaderSampledImageArrayNonUniformIndexing = true,
        .descriptorBindingSampledImageUpdateAfterBind = true,
        .descriptorBindingUpdateUnusedWhilePending = true,
        .descriptorBindingPartiallyBound = true,
        .runtimeDescriptorArray = true,
        .bufferDeviceAddress = true,
    };
    constexpr auto features13 = VkPhysicalDeviceVulkan13Features{
        .shaderDemoteToHelperInvocation = true, // `discard` compiles to demote with SPIR-V 1.6
        .synchronization2 = true,
        .dynamicRendering = true,
    };


    vkb::PhysicalDeviceSelector selector{ m_instance };
    auto phys_ret = selector
        .set_minimum_version(1, 3)
        .set_surface(m_surface)
        .require_present(true)
        .set_required_features_12(features12)
        .set_required_features_13(features13)
        .prefer_gpu_device_type(vkb::PreferredDeviceType::discrete)
        .select();

    if (!phys_ret) {
        std::cerr << "Failed to select physical device: " << phys_ret.error().message() << std::endl;
    }

    m_physicalDevice = phys_ret.value();

    vkb::DeviceBuilder device_builder{ phys_ret.value() };

    auto dev_ret = device_builder.build();
    if (!dev_ret) {
        std::cerr << "Failed to create Vulkan device: " << dev_ret.error().message() << std::endl;
    }

    m_device = std::move(dev_ret.value());

    volkLoadDevice(m_device.device);

    auto graphics_queue_ret = m_device.get_queue (vkb::QueueType::graphics);
    if (!graphics_queue_ret) {
        std::cerr << "Failed to get graphics queue. Error: " << graphics_queue_ret.error().message() << "\n";
    }
    m_graphicsQueue = graphics_queue_ret.value();

    DebugLabel::Init(this);
}

void womp::Device::CreateVma() {
    VmaVulkanFunctions vmaFunctions{};
    vmaFunctions.vkGetInstanceProcAddr               = vkGetInstanceProcAddr;
    vmaFunctions.vkGetDeviceProcAddr                 = vkGetDeviceProcAddr;
    vmaFunctions.vkGetPhysicalDeviceProperties       = vkGetPhysicalDeviceProperties;
    vmaFunctions.vkGetPhysicalDeviceMemoryProperties = vkGetPhysicalDeviceMemoryProperties;
    vmaFunctions.vkAllocateMemory                    = vkAllocateMemory;
    vmaFunctions.vkFreeMemory                        = vkFreeMemory;
    vmaFunctions.vkMapMemory                         = vkMapMemory;
    vmaFunctions.vkUnmapMemory                       = vkUnmapMemory;
    vmaFunctions.vkFlushMappedMemoryRanges           = vkFlushMappedMemoryRanges;
    vmaFunctions.vkInvalidateMappedMemoryRanges      = vkInvalidateMappedMemoryRanges;
    vmaFunctions.vkBindBufferMemory                  = vkBindBufferMemory;
    vmaFunctions.vkBindImageMemory                   = vkBindImageMemory;
    vmaFunctions.vkGetBufferMemoryRequirements       = vkGetBufferMemoryRequirements;
    vmaFunctions.vkGetImageMemoryRequirements        = vkGetImageMemoryRequirements;
    vmaFunctions.vkCreateBuffer                      = vkCreateBuffer;
    vmaFunctions.vkDestroyBuffer                     = vkDestroyBuffer;
    vmaFunctions.vkCreateImage                       = vkCreateImage;
    vmaFunctions.vkDestroyImage                      = vkDestroyImage;
    vmaFunctions.vkCmdCopyBuffer                     = vkCmdCopyBuffer;
    vmaFunctions.vkGetBufferMemoryRequirements2KHR   = vkGetBufferMemoryRequirements2;
    vmaFunctions.vkGetImageMemoryRequirements2KHR    = vkGetImageMemoryRequirements2;
    vmaFunctions.vkBindBufferMemory2KHR              = vkBindBufferMemory2;
    vmaFunctions.vkBindImageMemory2KHR               = vkBindImageMemory2;
    vmaFunctions.vkGetPhysicalDeviceMemoryProperties2KHR = vkGetPhysicalDeviceMemoryProperties2;
    vmaFunctions.vkGetDeviceBufferMemoryRequirements = vkGetDeviceBufferMemoryRequirements;
    vmaFunctions.vkGetDeviceImageMemoryRequirements  = vkGetDeviceImageMemoryRequirements;

    VmaAllocatorCreateInfo allocatorInfo{};
    allocatorInfo.instance          = m_instance.instance;
    allocatorInfo.physicalDevice    = m_physicalDevice.physical_device;
    allocatorInfo.device            = m_device.device;
    allocatorInfo.vulkanApiVersion  = VK_API_VERSION_1_3;
    allocatorInfo.flags             = VMA_ALLOCATOR_CREATE_BUFFER_DEVICE_ADDRESS_BIT;
    allocatorInfo.pVulkanFunctions  = &vmaFunctions;

    VK_CHECK(vmaCreateAllocator(&allocatorInfo, &m_allocator));
}

void womp::Device::CreateCommandPool() {
    const uint32_t graphicsQueueFamilyIndex = m_device.get_queue_index(vkb::QueueType::graphics).value();

    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.queueFamilyIndex = graphicsQueueFamilyIndex;
    poolInfo.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT | VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;

    if (vkCreateCommandPool(m_device.device, &poolInfo, nullptr, &m_commandPool) != VK_SUCCESS) {
        throw std::runtime_error("failed to create command pool!");
    }
}

void womp::Device::CreateTracyContext() {
#ifdef TRACY_ENABLE
    const VkCommandBufferAllocateInfo allocInfo{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = m_commandPool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1,
    };
    VkCommandBuffer cmd{};
    VK_CHECK(vkAllocateCommandBuffers(m_device.device, &allocInfo, &cmd));

    m_tracyContext = TracyVkContext(m_instance.instance, m_physicalDevice.physical_device, m_device.device,
                                    m_graphicsQueue, cmd, vkGetInstanceProcAddr, vkGetDeviceProcAddr);
    constexpr char name[] = "Graphics queue";
    TracyVkContextName(m_tracyContext, name, sizeof(name) - 1);

    vkFreeCommandBuffers(m_device.device, m_commandPool, 1, &cmd);
#endif
}
