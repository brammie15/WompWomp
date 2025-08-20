#ifndef FONT_H
#define FONT_H

#include <unordered_map>
#include <glm/glm.hpp>

#include "Rendering/Device.h"
#include "Rendering/Resources/Image.h"

#include <ft2build.h>

#include "Descriptors/DescriptorPool.h"

#include FT_FREETYPE_H

namespace womp {
    struct Character {
        glm::vec2 uvOffset;
        glm::vec2 uvSize;
        glm::ivec2 size;
        glm::ivec2 bearing;
        uint32_t advance;
    };

    class Font {
    public:
        friend class WompRenderer;
        explicit Font(Device& deviceRef, DescriptorPool& pool, const std::string& filepath, int pixelHeight);
        ~Font();

        const Character& GetCharacter(char c) const;
        VkDescriptorSet GetTextureDescriptorSet() const;

        int GetPixelHeight() const;

        glm::ivec2 MeasureString(const std::string& text) const;

    private:
        void LoadFont(const std::string& filepath, int pixelHeight);
        void CreateFontAtlas();

        Device& m_device;
        DescriptorPool& m_descriptorPool;

        // Vulkan handles for font atlas texture
        std::unique_ptr<Image> m_fontAtlasImage;
        VkDescriptorSet m_descriptorSet;

        std::unordered_map<char, Character> m_characters;
        int m_pixelHeight;

        std::vector<unsigned char> m_atlasPixels;
        int m_atlasWidth = 0;
        int m_atlasHeight = 0;

        // FreeType handles
        FT_Library m_ftLibrary;
        FT_Face m_ftFace;

    };
}

#endif //FONT_H
