#include <iostream>
#include <womp/WompRenderer.h>

#include "DebugLabel.h"
#include "Descriptors/DescriptorSetLayout.h"
#include "Descriptors/DescriptorWriter.h"

#include "basic_frag_spv.h"
#include "basic_vert_spv.h"



womp::WompRenderer::WompRenderer(Window& windowRef): m_framesInFlight(Swapchain::MAX_FRAMES_IN_FLIGHT) {
    m_renderer = std::make_unique<Renderer>(windowRef);

    Device& deviceRef = m_renderer->getDevice();
    m_device = &deviceRef;

    m_pendingDrawCommands.resize(m_framesInFlight * 10);

    m_descriptorPool = DescriptorPool::Builder(deviceRef)
            .SetName("WompRenderer Descriptor Pool")
            .setMaxSets(Swapchain::MAX_FRAMES_IN_FLIGHT * 100)
            .addPoolSize(VK_DESCRIPTOR_TYPE_SAMPLER, Swapchain::MAX_FRAMES_IN_FLIGHT * 100)
            .addPoolSize(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, Swapchain::MAX_FRAMES_IN_FLIGHT * 4)
            .addPoolSize(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, Swapchain::MAX_FRAMES_IN_FLIGHT * 100)
            .build();

    m_screenSizeDescriptorSetLayout = DescriptorSetLayout::Builder(deviceRef)
            .addBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT)
            .build();

    m_textureDescriptorSetLayout = DescriptorSetLayout::Builder(deviceRef)
            .addBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT)
            .build();

    const std::array descriptorSetLayouts = {
        m_screenSizeDescriptorSetLayout->getDescriptorSetLayout(),
        m_textureDescriptorSetLayout->getDescriptorSetLayout()
    };

    VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
    pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pipelineLayoutInfo.setLayoutCount = static_cast<uint32_t>(descriptorSetLayouts.size());
    pipelineLayoutInfo.pSetLayouts = descriptorSetLayouts.data();


    VkPushConstantRange pushConstantRange{};
    pushConstantRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    pushConstantRange.offset = 0;
    pushConstantRange.size = sizeof(PushConstants);
    pipelineLayoutInfo.pPushConstantRanges = &pushConstantRange;
    pipelineLayoutInfo.pushConstantRangeCount = 1;

    if (vkCreatePipelineLayout(deviceRef.GetVkDevice(), &pipelineLayoutInfo, nullptr, &m_pipelineLayout) != VK_SUCCESS) {
        throw std::runtime_error("Could not make pipleine layout");
    }

    PipelineConfigInfo pipelineConfig{};
    pipelineConfig.name = "WompRenderer Pipeline Config";
    Pipeline::DefaultPipelineConfigInfo(pipelineConfig);

    VkFormat swapchainFormat = m_renderer->getSwapchain().GetSwapChainImageFormat();

    pipelineConfig.pipelineLayout = m_pipelineLayout;
    pipelineConfig.colorAttachments = {swapchainFormat};

    pipelineConfig.inputAssemblyInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    pipelineConfig.rasterizationInfo.cullMode = VK_CULL_MODE_NONE;

    m_pipeline = std::make_unique<Pipeline>(
        deviceRef,
        reinterpret_cast<const uint8_t*>(basic_vert_spv),
        basic_vert_spv_len,
        reinterpret_cast<const uint8_t*>(basic_frag_spv),
        basic_frag_spv_len,
        pipelineConfig
    );

    // m_textureDescriptorSets.resize(Swapchain::MAX_FRAMES_IN_FLIGHT);
    m_screenSizeDescriptorSets.resize(Swapchain::MAX_FRAMES_IN_FLIGHT);

    m_dummyImage = std::make_unique<Image>(deviceRef, VkExtent2D{100, 100}, VK_FORMAT_R8G8B8A8_SRGB, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT, VMA_MEMORY_USAGE_GPU_ONLY);

    deviceRef.TransitionImageLayout(
        m_dummyImage->getImage(),
        VK_FORMAT_R8G8B8A8_SRGB,
        VK_IMAGE_LAYOUT_UNDEFINED,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        1
    );

    const auto dummyInfo = m_dummyImage->descriptorInfo();

    m_screenSizeUniformBuffers.resize(m_framesInFlight);


    for (size_t i{0}; i < m_framesInFlight; i++) {
        m_descriptorPool->allocateDescriptor(m_screenSizeDescriptorSetLayout->getDescriptorSetLayout(), m_screenSizeDescriptorSets[i]);

        m_screenSizeUniformBuffers[i] = std::make_unique<Buffer>(
            deviceRef,
            sizeof(glm::vec2),
            VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
            VMA_MEMORY_USAGE_CPU_TO_GPU,
            true
        );

        auto screenSizeInfo = m_screenSizeUniformBuffers[i]->descriptorInfo();
        DescriptorWriter(*m_screenSizeDescriptorSetLayout, *m_descriptorPool)
            .writeBuffer(0, &screenSizeInfo)
            .build(m_screenSizeDescriptorSets[i]);
    }

    const std::vector<Vertex> vertices = {
        { {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f} },  // bottom-left
        { {1.0f, 0.0f, 0.0f}, {1.0f, 0.0f} },  // bottom-right
        { {1.0f, 1.0f, 0.0f}, {1.0f, 1.0f} },  // top-right
        { {0.0f, 1.0f, 0.0f}, {0.0f, 1.0f} }   // top-left
    };

    const std::vector<uint32_t> indices = {
        0, 1, 2,
        2, 3, 0
    };

    const auto vertexStaging = std::make_unique<Buffer>(deviceRef, sizeof(Vertex) * 4, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_AUTO, true);
    vertexStaging->SetName("WompRenderer Vertex Staging Buffer");

    vertexStaging->map();
    vertexStaging->copyTo(vertices.data(), sizeof(Vertex) * vertices.size());
    vertexStaging->unmap();

    m_vertexBuffer = std::make_unique<Buffer>(
        deviceRef,
        sizeof(Vertex) * 4,
        VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        VMA_MEMORY_USAGE_AUTO,
        true
    );
    m_vertexBuffer->SetName("WompRenderer Vertex Buffer");

    vertexStaging->copyToBuffer(m_vertexBuffer.get(), sizeof(Vertex) * 4);

    const auto indexStaging = std::make_unique<Buffer>(
        deviceRef,
        sizeof(uint32_t) * 6, // 6 indices for two triangles
        VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        VMA_MEMORY_USAGE_AUTO,
        true
    );
    indexStaging->SetName("WompRenderer Index Staging Buffer");

    indexStaging->map();
    indexStaging->copyTo(indices.data(), sizeof(uint32_t) * indices.size());
    indexStaging->unmap();

    m_indexBuffer = std::make_unique<Buffer>(
        deviceRef,
        sizeof(uint32_t) * 6, // 6 indices for two triangles
        VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
        VMA_MEMORY_USAGE_AUTO,
        true
    );
    m_indexBuffer->SetName("WompRenderer Index Buffer");

    indexStaging->copyToBuffer(m_indexBuffer.get(), sizeof(uint32_t) * 6);

    m_offscreenScreenSizeBuffer = std::make_unique<Buffer>(
        *m_device,
        sizeof(ScreenSizeUBO),
        VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
        VMA_MEMORY_USAGE_CPU_TO_GPU
    );

    m_font = std::make_unique<Font>(deviceRef, *m_descriptorPool, "../resources/SpaceNova-6Rpd1.otf", 50);

    m_offscreenSizeDescriptorSetLayout = DescriptorSetLayout::Builder(deviceRef)
           .addBinding(0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT)
           .build();

    m_offscreenScreenSizeBuffer = std::make_unique<Buffer>(
        deviceRef,
        sizeof(glm::vec2),
        VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
        VMA_MEMORY_USAGE_CPU_TO_GPU,
        true
    );

    auto offscreenBufferInfo = m_offscreenScreenSizeBuffer->descriptorInfo();

    DescriptorWriter writer(*m_offscreenSizeDescriptorSetLayout,  *m_descriptorPool);
    writer.writeBuffer(0, &offscreenBufferInfo);
    writer.build(m_offscreenScreenSizeDescriptorSet);

}

womp::WompRenderer::~WompRenderer() {
    m_offscreenScreenSizeBuffer.reset();
    m_offscreenSizeDescriptorSetLayout.reset();
    m_vertexBuffer.reset();
    m_indexBuffer.reset();
    m_dummyImage.reset();
    m_pipeline.reset();
    m_descriptorPool.reset();
    m_textureDescriptorSetLayout.reset();
    m_screenSizeDescriptorSetLayout.reset();
    m_screenSizeUniformBuffers.clear();
    m_font.reset();
    for (auto& [handle, texture]: m_textures) {
        texture.image.reset();
    }
    m_pendingDrawCommands.clear();

    vkDestroyPipelineLayout(m_renderer->getDevice().GetVkDevice(), m_pipelineLayout, nullptr);
    this->waitIdle();
    m_renderer.reset();
}

void womp::WompRenderer::drawTexture(TextureHandle image, WP_Rect srcRect, WP_Rect dstRect, glm::vec4 color) {;
    m_pendingDrawCommands.push_back(DrawCommand{
        .texture = image,
        .srcRect = srcRect,
        .dstRect = dstRect,
        .color = color
    });
}

void womp::WompRenderer::drawTexture(TextureHandle image, WP_Rect srcRect, WP_Rect dstRect, float rotation, glm::vec4 color) {
    m_pendingDrawCommands.push_back(DrawCommand{
        .texture = image,
        .srcRect = srcRect,
        .dstRect = dstRect,
        .rotation = rotation,
        .color = color
    });
}

void womp::WompRenderer::drawTexture(TextureHandle image, glm::vec2 position, glm::vec2 size, glm::vec4 color) {
    glm::vec2 textureSize = m_textures[image].size;
    const WP_Rect srcRect{0, 0, textureSize.x, textureSize.y};
    const WP_Rect dstRect{position.x, position.y, size.x, size.y};
    drawTexture(image, srcRect, dstRect, color);
}

womp::TextureHandle womp::WompRenderer::RenderText(Font* font, const std::string& text) {
    glm::ivec2 size = font->MeasureString(text);
    // std::cout << "Measured text size: " << size.x << "x" << size.y << std::endl;
    auto image = std::make_unique<Image>(
        *m_device,
        VkExtent2D{static_cast<uint32_t>(size.x), static_cast<uint32_t>(size.y)},
        VK_FORMAT_B8G8R8A8_SRGB,
        VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        VMA_MEMORY_USAGE_GPU_ONLY
    );

    VkCommandBuffer cmd = m_device->beginSingleTimeCommands();
    image->TransitionImageLayout(cmd,
        VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
    );

    // 4. Begin dynamic rendering
    VkRenderingAttachmentInfo colorAttachment{};
    colorAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    colorAttachment.imageView = image->GetImageView();
    colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
    colorAttachment.loadOp  = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.clearValue.color = {0.0f, 0.0f, 0.0f, 0.0f}; // transparent bg

    VkRenderingInfo renderingInfo{};
    renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    renderingInfo.renderArea.offset = {0, 0};
    renderingInfo.renderArea.extent = { static_cast<uint32_t>(size.x), static_cast<uint32_t>(size.y) };
    renderingInfo.layerCount = 1;
    renderingInfo.colorAttachmentCount = 1;
    renderingInfo.pColorAttachments = &colorAttachment;

    vkCmdBeginRendering(cmd, &renderingInfo);

    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width  = static_cast<float>(size.x);
    viewport.height = static_cast<float>(size.y);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;
    vkCmdSetViewport(cmd, 0, 1, &viewport);

    VkRect2D scissor{};
    scissor.offset = {0, 0};
    scissor.extent = { static_cast<uint32_t>(size.x), static_cast<uint32_t>(size.y) };
    vkCmdSetScissor(cmd, 0, 1, &scissor);

    m_pipeline->bind(cmd);
    VkBuffer vertexBuffers[] = { m_vertexBuffer->getBuffer() };
    VkDeviceSize offsets[] = {0};
    vkCmdBindVertexBuffers(cmd, 0, 1, vertexBuffers, offsets);
    vkCmdBindIndexBuffer(cmd, m_indexBuffer->getBuffer(), 0, VK_INDEX_TYPE_UINT32);

    glm::vec2 screenSize{ size.x, size.y };
    m_offscreenScreenSizeBuffer->copyTo(&screenSize, sizeof(screenSize));
    m_offscreenScreenSizeBuffer->flush();

    vkCmdBindDescriptorSets(
        cmd,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        m_pipelineLayout,
        0,
        1,
        &m_offscreenScreenSizeDescriptorSet,
        0,
        nullptr
    );

    glm::vec2 pen(0.0f, 0.0f);  // Start from top-left
    for (char c : text) {
        const auto& ch = font->GetCharacter(c);

        WP_Rect srcRect {
            ch.uvOffset.x,
            ch.uvOffset.y - ch.uvSize.y, // Adjust y to account for OpenGL texture coordinate system
            ch.uvSize.x,
            ch.uvSize.y
        };

        WP_Rect dstRect {
            pen.x + ch.bearing.x,
            pen.y - (ch.size.y - ch.bearing.y), // Adjust y to account for bearing
            static_cast<float>(ch.size.x),
            static_cast<float>(ch.size.y)
        };

        // std::cout << "Drawing character '" << c << "' at pen position: " << pen.x << ", " << pen.y << std::endl;
        // // print src rect
        // std::cout << "Source Rect: (" << srcRect.x << ", " << srcRect.y << ", " << srcRect.width << ", " << srcRect.height << ")" << std::endl;
        // std::cout << "Destination Rect: (" << dstRect.x << ", " << dstRect.y << ", " << dstRect.width << ", " << dstRect.height << ")" << std::endl;
        // std::cout << std::endl;

        PushConstants push = {
            .srcRect = srcRect.toVec4(),
            .dstRect = dstRect.toVec4(),
            .rotation = 0.0f,
            .color = glm::vec4(1.0f)
        };

        vkCmdPushConstants(cmd, m_pipelineLayout,
            VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
            0, sizeof(PushConstants), &push);

        auto fontTexture = font->GetTextureDescriptorSet();
        vkCmdBindDescriptorSets(cmd,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m_pipelineLayout,
            1, 1, &fontTexture,
            0, nullptr);

        vkCmdDrawIndexed(cmd, 6, 1, 0, 0, 0);

        pen.x += ch.advance;
    }

    vkCmdEndRendering(cmd);

    // 7. Transition to shader-readable
    image->TransitionImageLayout(cmd,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT
    );

    m_device->endSingleTimeCommands(cmd);

    // 8. Wrap into TextureHandle
    VkDescriptorSet set;
    m_descriptorPool->allocateDescriptor(m_textureDescriptorSetLayout->getDescriptorSetLayout(), set);

    auto imageInfo = image->descriptorInfo();
    DescriptorWriter(*m_textureDescriptorSetLayout, *m_descriptorPool)
        .writeImage(0, &imageInfo)
        .build(set);

    Texture tex {
        .image = std::move(image),
        .descriptorSet = set,
        .size = glm::vec2(size)
    };

    TextureHandle handle = m_nextHandle++;
    m_textures.emplace(handle, std::move(tex));
    return handle;
}

void womp::WompRenderer::render() {
    if (const VkCommandBuffer commandBuffer = m_renderer->BeginFrame()) {
        const int frameIndex = m_renderer->getFrameIndex();

        const auto& screenSizeBuffer = m_screenSizeUniformBuffers[frameIndex];
        const glm::vec2 screenSize{ m_renderer->getSwapchain().GetWidth(), m_renderer->getSwapchain().GetHeight() };
        screenSizeBuffer->copyTo(&screenSize, sizeof(screenSize));
        screenSizeBuffer->flush();


        m_renderer->beginSwapChainRenderPass(commandBuffer);
        DebugLabel::BeginCmdLabel(commandBuffer, "Draw Textures", glm::vec4(0.1f, 0.8f, 0.2f, 1));

        m_pipeline->bind(commandBuffer);
        const VkBuffer vertexBuffers[] = {m_vertexBuffer->getBuffer()};
        constexpr VkDeviceSize offsets[] = {0};
        vkCmdBindVertexBuffers(commandBuffer, 0, 1, vertexBuffers, offsets);
        vkCmdBindIndexBuffer(commandBuffer, m_indexBuffer->getBuffer(), 0, VK_INDEX_TYPE_UINT32);


        vkCmdBindDescriptorSets(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m_pipelineLayout,
            0,
            1,
            &m_screenSizeDescriptorSets[frameIndex],
            0,
            nullptr
        );

        for (const auto& cmd: m_pendingDrawCommands) {
            auto it = m_textures.find(cmd.texture);
            if (it == m_textures.end()) continue;

            const Texture& tex = it->second;

            glm::vec4 srcUV = cmd.srcRect.toVec4();
            if (srcUV.z > 0 && srcUV.w > 0) {
                srcUV.x /= tex.size.x;
                srcUV.y /= tex.size.y;
                srcUV.z /= tex.size.x;
                srcUV.w /= tex.size.y;
            } else {
                srcUV = glm::vec4(0, 0, 1, 1);
            }

            PushConstants push = {
                .srcRect = srcUV,
                .dstRect = cmd.dstRect.toVec4(),
                .rotation = cmd.rotation,
                .color = cmd.color
            };

            vkCmdPushConstants(commandBuffer, m_pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(PushConstants), &push);

            vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipelineLayout, 1, 1, &tex.descriptorSet, 0, nullptr);

            vkCmdDrawIndexed(commandBuffer, 6, 1, 0, 0, 0);
        }

        DebugLabel::EndCmdLabel(commandBuffer);
        m_renderer->endSwapChainRenderPass(commandBuffer);
        m_renderer->endFrame();

        // Clear draw queue AFTER render is finished
        processPendingDeletions();
        m_pendingDrawCommands.clear();
    }
}


womp::TextureHandle womp::WompRenderer::createTexture(const std::string& filepath) {
    Device& device = m_renderer->getDevice();

    auto image = std::make_unique<Image>(
        device,
        filepath,
        VK_FORMAT_R8G8B8A8_SRGB,
        VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        VMA_MEMORY_USAGE_GPU_ONLY,
        VK_FILTER_LINEAR
    );

    device.TransitionImageLayout(
        image->getImage(),
        VK_FORMAT_R8G8B8A8_SRGB,
        VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
        1
    );

    VkDescriptorSet set;

    m_descriptorPool->allocateDescriptor(m_textureDescriptorSetLayout->getDescriptorSetLayout(), set);

    const auto imageInfo = image->descriptorInfo();

    DescriptorWriter(*m_textureDescriptorSetLayout, *m_descriptorPool)
            .writeImage(0, &imageInfo)
            .build(set);

    const auto imageSize = glm::vec2(image->GetExtent().width, image->GetExtent().height);

    Texture tex{
        .image = std::move(image),
        .descriptorSet = set,
        .size = imageSize,
    };

    TextureHandle handle = m_nextHandle++;
    m_textures.emplace(handle, std::move(tex));
    return handle;
}

glm::vec2 womp::WompRenderer::getTextureSize(const TextureHandle handle) const {
    const auto it = m_textures.find(handle);
    if (it != m_textures.end()) {
        return glm::vec2(it->second.size);
    }
    return glm::vec2(0.0f);
}

void womp::WompRenderer::destroyTexture(const TextureHandle handle) {
    m_pendingDeletions.push_back({handle, m_renderer->getFrameIndex()});
}

void womp::WompRenderer::waitIdle() const {
    vkDeviceWaitIdle(m_renderer->getDevice().GetVkDevice());
}

void womp::WompRenderer::processPendingDeletions() {
    // uint64_t safeFrame = m_renderer->getCompletedFrameIndex();
    // // this should return the last fully-finished frame index (fence signaled)
    //
    // auto it = m_pendingDeletions.begin();
    // while (it != m_pendingDeletions.end()) {
    //     if (it->frameIndex <= safeFrame) {
    //         auto texIt = m_textures.find(it->handle);
    //         if (texIt != m_textures.end()) {
    //             texIt->second.image.reset();
    //             m_textures.erase(texIt);
    //         }
    //         it = m_pendingDeletions.erase(it);
    //     } else {
    //         ++it;
    //     }
    // }
}
