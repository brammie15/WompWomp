#include "WompRenderer.h"

#include <algorithm>
#include <iostream>

#include "DebugLabel.h"
#include "Core/Profiling.h"

#include "sprite_frag_spv.h"
#include "sprite_vert_spv.h"

namespace {
    constexpr size_t InitialSpriteCapacity = 256;
    constexpr uint32_t VerticesPerSprite = 6;
    constexpr VkShaderStageFlags PushConstantStages = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    constexpr VkBufferUsageFlags SpriteBufferUsage =
        VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_SHADER_DEVICE_ADDRESS_BIT;
}

womp::WompRenderer::WompRenderer(Window& windowRef, bool vsync) {
    m_renderer = std::make_unique<Renderer>(windowRef, vsync);
    m_device = &m_renderer->getDevice();

    m_bindless.init(m_device->GetVkDevice(), m_device->GetPhysicalDevice());

    {
        constexpr uint32_t magenta = 0xFFFF00FF;
        m_fallbackImage = std::make_unique<Image>(*m_device, VkExtent2D{1, 1}, VK_FORMAT_R8G8B8A8_SRGB, &magenta);
        m_fallbackImage->setName("WompRenderer Fallback Image");
        m_bindless.setFallbackImage(m_fallbackImage->GetImageView());
    }

    {
        constexpr uint32_t white = 0xFFFFFFFF;
        m_whiteImage = std::make_unique<Image>(*m_device, VkExtent2D{1, 1}, VK_FORMAT_R8G8B8A8_SRGB, &white);
        m_whiteImage->setName("WompRenderer White Image");
        m_whiteBindlessId = m_bindless.addImage(m_whiteImage->GetImageView());
    }

    {
        constexpr VkPushConstantRange pushConstantRange{
            .stageFlags = PushConstantStages,
            .offset = 0,
            .size = sizeof(PushConstants),
        };
        const VkDescriptorSetLayout setLayout = m_bindless.getDescSetLayout();
        const VkPipelineLayoutCreateInfo pipelineLayoutInfo{
            .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
            .setLayoutCount = 1,
            .pSetLayouts = &setLayout,
            .pushConstantRangeCount = 1,
            .pPushConstantRanges = &pushConstantRange,
        };
        if (vkCreatePipelineLayout(m_device->GetVkDevice(), &pipelineLayoutInfo, nullptr, &m_pipelineLayout) != VK_SUCCESS) {
            throw std::runtime_error("Could not make pipeline layout");
        }
    }

    m_pipeline = createPipeline(m_renderer->getSwapchain().GetSwapChainImageFormat());

    for (auto& spriteBuffer : m_spriteBuffers) {
        ensureSpriteCapacity(spriteBuffer, InitialSpriteCapacity);
    }
    m_frameSprites.reserve(InitialSpriteCapacity);
}

womp::WompRenderer::~WompRenderer() {
    waitIdle();
    m_deletionQueue.flushAll();

    m_textures.clear();
    m_fonts.clear();
    for (auto& spriteBuffer : m_spriteBuffers) {
        spriteBuffer.buffer.reset();
    }
    m_pipeline.reset();
    vkDestroyPipelineLayout(m_device->GetVkDevice(), m_pipelineLayout, nullptr);

    m_bindless.cleanup();
    m_fallbackImage.reset();
    m_whiteImage.reset();
    m_renderer.reset();
}

std::unique_ptr<womp::Pipeline> womp::WompRenderer::createPipeline(VkFormat colorFormat) const {
    PipelineConfigInfo config{};
    Pipeline::DefaultPipelineConfigInfo(config);
    config.name = "WompRenderer Sprites";
    config.pipelineLayout = m_pipelineLayout;
    config.colorAttachments = {colorFormat};

    config.colorBlendAttachment.blendEnable = VK_TRUE;
    config.colorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    config.colorBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    config.colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
    config.colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    config.colorBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    config.colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;

    return std::make_unique<Pipeline>(
        *m_device,
        sprite_vert_spv, sprite_vert_spv_len,
        sprite_frag_spv, sprite_frag_spv_len,
        config);
}

std::unique_ptr<womp::Buffer> womp::WompRenderer::createSpriteBuffer(size_t spriteCount, VkDeviceAddress& outAddress) const {
    auto buffer = std::make_unique<Buffer>(*m_device, spriteCount * sizeof(Sprite), SpriteBufferUsage);

    const VkBufferDeviceAddressInfo addressInfo{
        .sType = VK_STRUCTURE_TYPE_BUFFER_DEVICE_ADDRESS_INFO,
        .buffer = buffer->getBuffer(),
    };
    outAddress = vkGetBufferDeviceAddress(m_device->GetVkDevice(), &addressInfo);
    return buffer;
}

void womp::WompRenderer::ensureSpriteCapacity(SpriteBuffer& spriteBuffer, size_t spriteCount) const {
    if (spriteBuffer.buffer && spriteBuffer.capacity >= spriteCount) {
        return;
    }

    size_t capacity = std::max(spriteBuffer.capacity, InitialSpriteCapacity);
    while (capacity < spriteCount) {
        capacity *= 2;
    }

    spriteBuffer.buffer = createSpriteBuffer(capacity, spriteBuffer.address);
    spriteBuffer.buffer->SetName("WompRenderer Sprite Buffer");
    spriteBuffer.capacity = capacity;
}

void womp::WompRenderer::drawTexture(TextureHandle image, WP_Rect srcRect, WP_Rect dstRect, glm::vec4 color) {
    drawTexture(image, srcRect, dstRect, 0.0f, color);
}

void womp::WompRenderer::drawTexture(TextureHandle image, WP_Rect srcRect, WP_Rect dstRect, float rotation, glm::vec4 color, Flip flip) {
    const auto it = m_textures.find(image);
    if (it == m_textures.end()) {
        std::cerr << "Texture with handle " << image << " not found!" << std::endl;
        return;
    }
    const Texture& tex = it->second;

    // Source rect is in pixels, the shader wants UVs
    glm::vec4 srcUV = srcRect.toVec4();
    if (srcUV.z > 0 && srcUV.w > 0) {
        srcUV.x /= tex.size.x;
        srcUV.y /= tex.size.y;
        srcUV.z /= tex.size.x;
        srcUV.w /= tex.size.y;
    } else {
        srcUV = glm::vec4(0, 0, 1, 1);
    }

    // The shader computes uv = offset + corner * size, so starting at the far edge with a
    // negative size samples the source rect backwards
    const auto flipBits = static_cast<uint32_t>(flip);
    if (flipBits & static_cast<uint32_t>(Flip::Horizontal)) {
        srcUV.x += srcUV.z;
        srcUV.z = -srcUV.z;
    }
    if (flipBits & static_cast<uint32_t>(Flip::Vertical)) {
        srcUV.y += srcUV.w;
        srcUV.w = -srcUV.w;
    }

    m_frameSprites.push_back(Sprite{
        .uvRect = srcUV,
        .dstRect = dstRect.toVec4(),
        .color = color,
        .rotation = rotation,
        .textureId = tex.bindlessId,
        .samplerId = BindlessSetManager::NearestSamplerId,
    });
}

void womp::WompRenderer::drawTexture(TextureHandle image, glm::vec2 position, glm::vec2 size, glm::vec4 color) {
    const glm::vec2 textureSize = getTextureSize(image);
    const WP_Rect srcRect{0, 0, textureSize.x, textureSize.y};
    const WP_Rect dstRect{position.x, position.y, size.x, size.y};
    drawTexture(image, srcRect, dstRect, color);
}

void womp::WompRenderer::drawTexture(TextureHandle image, glm::vec2 position, glm::vec2 size, Flip flip, glm::vec4 color) {
    const glm::vec2 textureSize = getTextureSize(image);
    const WP_Rect srcRect{0, 0, textureSize.x, textureSize.y};
    const WP_Rect dstRect{position.x, position.y, size.x, size.y};
    drawTexture(image, srcRect, dstRect, 0.0f, color, flip);
}

void womp::WompRenderer::drawTexture(TextureHandle image, glm::vec2 postion) {
    const glm::vec2 textureSize = getTextureSize(image);
    const WP_Rect srcRect{0, 0, textureSize.x, textureSize.y};
    const WP_Rect dstRect{postion.x, postion.y, textureSize.x, textureSize.y};
    drawTexture(image, srcRect, dstRect);
}

void womp::WompRenderer::drawRect(WP_Rect dst, glm::vec4 color, float rotation) {
    m_frameSprites.push_back(Sprite{
        .uvRect = {0.0f, 0.0f, 1.0f, 1.0f},
        .dstRect = dst.toVec4(),
        .color = color,
        .rotation = rotation,
        .textureId = m_whiteBindlessId,
        .samplerId = BindlessSetManager::NearestSamplerId,
    });
}

const womp::Font* womp::WompRenderer::findFont(FontHandle font) const {
    const auto it = m_fonts.find(font);
    if (it == m_fonts.end()) {
        std::cerr << "Font not found: " << font << std::endl;
        return nullptr;
    }
    return it->second.get();
}

void womp::WompRenderer::drawText(FontHandle font, const std::string& text, glm::vec2 position, glm::vec4 color) {
    const Font* fontPtr = findFont(font);
    if (!fontPtr) {
        return;
    }

    glm::vec2 pen = position;
    for (const char c : text) {
        const Character* ch = fontPtr->FindCharacter(c);
        if (!ch) {
            continue;
        }
        if (ch->size.x > 0 && ch->size.y > 0) {
            m_frameSprites.push_back(Sprite{
                .uvRect = {ch->uvOffset.x, ch->uvOffset.y - ch->uvSize.y, ch->uvSize.x, ch->uvSize.y},
                .dstRect = {
                    pen.x + static_cast<float>(ch->bearing.x),
                    pen.y - static_cast<float>(ch->size.y - ch->bearing.y),
                    static_cast<float>(ch->size.x),
                    static_cast<float>(ch->size.y),
                },
                .color = color,
                .rotation = 0.0f,
                .textureId = fontPtr->m_atlasBindlessId,
                .samplerId = BindlessSetManager::LinearSamplerId,
            });
        }
        pen.x += static_cast<float>(ch->advance);
    }
}

glm::vec2 womp::WompRenderer::measureText(FontHandle font, const std::string& text) const {
    if (const Font* fontPtr = findFont(font)) {
        return glm::vec2(fontPtr->MeasureString(text));
    }
    return glm::vec2(0.0f);
}

void womp::WompRenderer::render() {
    ZoneScopedN("WompRenderer::render");
    TracyPlot("Sprites", static_cast<int64_t>(m_frameSprites.size()));

    const VkCommandBuffer commandBuffer = m_renderer->BeginFrame();
    if (!commandBuffer) {
        m_frameSprites.clear();
        FrameMark;
        return;
    }
    const TracyVkCtx tracyContext = m_device->getTracyContext();

    if (m_frameNumber >= Swapchain::MAX_FRAMES_IN_FLIGHT) {
        m_deletionQueue.flush(m_frameNumber - Swapchain::MAX_FRAMES_IN_FLIGHT);
    }

    const int frameIndex = m_renderer->getFrameIndex();

    SpriteBuffer& spriteBuffer = m_spriteBuffers[frameIndex];
    if (!m_frameSprites.empty()) {
        ZoneScopedN("Upload sprites");
        ensureSpriteCapacity(spriteBuffer, m_frameSprites.size());
        spriteBuffer.buffer->copyTo(m_frameSprites.data(), m_frameSprites.size() * sizeof(Sprite));
    }

    {
        TracyVkZone(tracyContext, commandBuffer, "Frame");
        m_renderer->beginSwapChainRenderPass(commandBuffer);
        DebugLabel::BeginCmdLabel(commandBuffer, "Draw Sprites", glm::vec4(0.1f, 0.8f, 0.2f, 1));

        if (!m_frameSprites.empty()) {
            TracyVkZone(tracyContext, commandBuffer, "Draw sprites");
            m_pipeline->bind(commandBuffer);
            vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipelineLayout,
                                    0, 1, &m_bindless.getDescSet(), 0, nullptr);

            const Swapchain& swapchain = m_renderer->getSwapchain();
            const PushConstants push{
                .spriteBuffer = spriteBuffer.address,
                .screenSize = {static_cast<float>(swapchain.GetWidth()), static_cast<float>(swapchain.GetHeight())},
            };
            vkCmdPushConstants(commandBuffer, m_pipelineLayout, PushConstantStages, 0, sizeof(PushConstants), &push);

            vkCmdDraw(commandBuffer, VerticesPerSprite, static_cast<uint32_t>(m_frameSprites.size()), 0, 0);
        }

        DebugLabel::EndCmdLabel(commandBuffer);
        m_renderer->endSwapChainRenderPass(commandBuffer);
    }

    TracyVkCollect(tracyContext, commandBuffer);
    m_renderer->endFrame();

    ++m_frameNumber;
    m_frameSprites.clear();
    FrameMark;
}

womp::TextureHandle womp::WompRenderer::registerTexture(std::unique_ptr<Image> image, glm::vec2 size) {
    const uint32_t bindlessId = m_bindless.addImage(image->GetImageView());

    const TextureHandle handle = m_nextHandle++;
    m_textures.emplace(handle, Texture{
        .image = std::move(image),
        .size = size,
        .bindlessId = bindlessId,
    });
    return handle;
}

womp::TextureHandle womp::WompRenderer::createTexture(const std::string& filepath) {
    ZoneScoped;
    ZoneText(filepath.c_str(), filepath.size());
    auto image = std::make_unique<Image>(*m_device, filepath, VK_FORMAT_R8G8B8A8_SRGB);
    if (!image->isValid()) {
        return INVALID_TEXTURE_HANDLE; // Image already logged why
    }
    const auto size = glm::vec2(image->GetExtent().width, image->GetExtent().height);
    return registerTexture(std::move(image), size);
}

womp::TextureHandle womp::WompRenderer::createTexture(glm::vec2 size, const void* pixelData) {
    ZoneScoped;
    const VkExtent2D extent{static_cast<uint32_t>(size.x), static_cast<uint32_t>(size.y)};
    auto image = std::make_unique<Image>(*m_device, extent, VK_FORMAT_R8G8B8A8_SRGB, pixelData);
    return registerTexture(std::move(image), size);
}

glm::vec2 womp::WompRenderer::getTextureSize(const TextureHandle handle) const {
    const auto it = m_textures.find(handle);
    if (it != m_textures.end()) {
        return it->second.size;
    }
    return glm::vec2(0.0f);
}

void womp::WompRenderer::destroyTexture(const TextureHandle handle) {
    const auto it = m_textures.find(handle);
    if (it == m_textures.end()) {
        return;
    }

    auto retired = std::make_shared<Texture>(std::move(it->second));
    m_textures.erase(it);

    deferDestroy([this, retired] {
        m_bindless.removeImage(retired->bindlessId);
        retired->image.reset();
    });
}

void womp::WompRenderer::deferDestroy(std::function<void()>&& deleter) {
    m_deletionQueue.push(m_frameNumber, std::move(deleter));
}

womp::FontHandle womp::WompRenderer::createFont(const std::string& filepath, int fontSize) {
    ZoneScoped;
    ZoneText(filepath.c_str(), filepath.size());
    auto font = std::make_unique<Font>(*m_device, filepath, fontSize);
    font->m_atlasBindlessId = m_bindless.addImage(font->m_fontAtlasImage->GetImageView());

    const FontHandle handle = m_nextFontHandle++;
    m_fonts.emplace(handle, std::move(font));
    return handle;
}

void womp::WompRenderer::waitIdle() const {
    vkDeviceWaitIdle(m_device->GetVkDevice());
}
