#ifndef TEXTURERENDERER_H
#define TEXTURERENDERER_H
#include <cstdint>

#include "Descriptors/DescriptorPool.h"
#include "Rendering/Swapchain.h"
#include "Rendering/Resources/Image.h"
#include "womp/WompMath.h"

namespace womp {
    using TextureHandle = uint32_t;

    struct TextureDrawCommand {
        TextureHandle texture;
        WP_Rect srcRect;  // Source rectangle in texture coordinates
        WP_Rect dstRect;  // Destination rectangle in screen coordinates
        float rotation = 0.0f;  // Rotation in radians
        glm::vec4 color = glm::vec4(1.0f);  // Color modulation
    };

    struct Texture {
        std::unique_ptr<Image> image;
        VkDescriptorSet descriptorSet;
        glm::ivec2 size;
    };

    struct alignas(16) PushConstants {
        glm::vec4 srcRect;  // x, y, width, height
        glm::vec4 dstRect;
        float rotation;
        float _pad[3];
        glm::vec4 color;
    };


    class TextureRenderer {
    public:
        explicit TextureRenderer();

        void drawTexture(TextureHandle image, WP_Rect srcRect, WP_Rect dstRect, glm::vec4 color = glm::vec4(1.0f));
        void drawTexture(TextureHandle image, WP_Rect srcRect, WP_Rect dstRect, float rotation, glm::vec4 color = glm::vec4(1.0f));
        void drawTexture(TextureHandle image, glm::vec2 position, glm::vec2 size, glm::vec4 color = glm::vec4(1.0f));

        void render(VkCommandBuffer commandBuffer, uint32_t frameIndex);
    private:

        Device& m_device;

        std::vector<TextureDrawCommand> m_pendingDrawCommands;

        std::unique_ptr<DescriptorPool> m_descriptorPool;
        uint32_t m_framesInFlight = Swapchain::MAX_FRAMES_IN_FLIGHT;


        std::vector<VkDescriptorSet> m_textureDescriptorSets;
    };
}


#endif //TEXTURERENDERER_H
