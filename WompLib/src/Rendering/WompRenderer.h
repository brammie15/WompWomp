#ifndef WOMPRENDERER_H
#define WOMPRENDERER_H

#include <array>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "Rendering/DeletionQueue.h"
#include "Rendering/Pipeline.h"
#include "Rendering/Renderer.h"
#include "Rendering/Resources/BindlessSetManager.h"
#include "Rendering/Resources/Buffer.h"
#include "Rendering/Text/Font.h"
#include "Core/WompMath.h"

#if __has_include(<glm/glm.hpp>)
#include <glm/glm.hpp>
#else
#include <glm.hpp>
#endif

namespace womp {

    using TextureHandle = uint32_t;
    using FontHandle = uint32_t;

    constexpr TextureHandle INVALID_TEXTURE_HANDLE = 0;

    // Mirrors the image inside its destination rect; the rect itself doesn't move
    enum class Flip : uint32_t {
        None = 0,
        Horizontal = 1 << 0, // left <-> right, e.g. a character facing the other way
        Vertical = 1 << 1,   // top <-> bottom
        Both = Horizontal | Vertical,
    };

    class WompRenderer {
    public:
        explicit WompRenderer(Window& windowRef, bool vsync = true);
        ~WompRenderer();

        WompRenderer(const WompRenderer&) = delete;
        WompRenderer& operator=(const WompRenderer&) = delete;

        // Texture stuff
        void drawTexture(TextureHandle image, WP_Rect srcRect, WP_Rect dstRect, glm::vec4 color = glm::vec4(1.0f));
        void drawTexture(TextureHandle image, WP_Rect srcRect, WP_Rect dstRect, float rotation, glm::vec4 color = glm::vec4(1.0f), Flip flip = Flip::None);
        void drawTexture(TextureHandle image, glm::vec2 position, glm::vec2 size, glm::vec4 color = glm::vec4(1.0f));
        void drawTexture(TextureHandle image, glm::vec2 position, glm::vec2 size, Flip flip, glm::vec4 color = glm::vec4(1.0f));
        void drawTexture(TextureHandle image, glm::vec2 postion);
        TextureHandle createTexture(const std::string& filepath);
        TextureHandle createTexture(glm::vec2 size, const void* pixelData);
        glm::vec2 getTextureSize(TextureHandle handle) const;
        void destroyTexture(TextureHandle handle);

        // Plain filled rect, rotation is in radians around its centre
        void drawRect(WP_Rect dst, glm::vec4 color, float rotation = 0.0f);

        FontHandle createFont(const std::string& filepath, int fontSize = 16);

        void drawText(FontHandle font, const std::string& text, glm::vec2 position, glm::vec4 color = glm::vec4(1.0f));
        [[nodiscard]] glm::vec2 measureText(FontHandle font, const std::string& text) const;

        void render();
        void waitIdle() const;

        // On: frame rate capped to the monitor, no tearing. Off: as fast as possible.
        // Changing it rebuilds the swapchain before the next frame.
        void setVSync(bool enabled) { m_renderer->setVSync(enabled); }
        [[nodiscard]] bool isVSync() const { return m_renderer->isVSync(); }

    private:
        // Mirrors Sprite in sprite.glsl (std430)
        struct Sprite {
            glm::vec4 uvRect;   // xy = UV offset, zw = UV size
            glm::vec4 dstRect;  // xy = screen position (pixels), zw = size (pixels)
            glm::vec4 color;
            float rotation;
            uint32_t textureId;
            uint32_t samplerId;
            uint32_t _pad;
        };
        static_assert(sizeof(Sprite) == 64);

        struct PushConstants {
            VkDeviceAddress spriteBuffer;
            glm::vec2 screenSize;
        };
        static_assert(sizeof(PushConstants) == 16);

        struct Texture {
            std::unique_ptr<Image> image;
            glm::vec2 size{};
            uint32_t bindlessId{0};
        };

        struct SpriteBuffer {
            std::unique_ptr<Buffer> buffer;
            VkDeviceAddress address{0};
            size_t capacity{0}; // in sprites
        };

        std::unique_ptr<Pipeline> createPipeline(VkFormat colorFormat) const;
        [[nodiscard]] const Font* findFont(FontHandle font) const;
        std::unique_ptr<Buffer> createSpriteBuffer(size_t spriteCount, VkDeviceAddress& outAddress) const;
        void ensureSpriteCapacity(SpriteBuffer& spriteBuffer, size_t spriteCount) const;

        TextureHandle registerTexture(std::unique_ptr<Image> image, glm::vec2 size);

        void deferDestroy(std::function<void()>&& deleter);

        Device* m_device{};
        std::unique_ptr<Renderer> m_renderer;

        BindlessSetManager m_bindless{};
        DeletionQueue m_deletionQueue{};
        uint64_t m_frameNumber{0}; // frames submitted so far

        VkPipelineLayout m_pipelineLayout{VK_NULL_HANDLE};
        std::unique_ptr<Pipeline> m_pipeline;

        std::array<SpriteBuffer, Swapchain::MAX_FRAMES_IN_FLIGHT> m_spriteBuffers{};
        std::vector<Sprite> m_frameSprites{};

        std::unique_ptr<Image> m_fallbackImage;

        // 1x1 white, so a plain rect is just a sprite tinted with its color
        std::unique_ptr<Image> m_whiteImage;
        uint32_t m_whiteBindlessId{0};

        std::unordered_map<TextureHandle, Texture> m_textures{};
        TextureHandle m_nextHandle = 1;

        std::unordered_map<FontHandle, std::unique_ptr<Font>> m_fonts{};
        FontHandle m_nextFontHandle = 1;
    };
}

#endif //WOMPRENDERER_H
