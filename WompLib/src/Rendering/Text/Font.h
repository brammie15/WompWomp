#ifndef FONT_H
#define FONT_H

#include <unordered_map>

#if __has_include(<glm/glm.hpp>)
#include <glm/glm.hpp>
#else
#include <glm.hpp>
#endif


#include "Rendering/Device.h"
#include "Rendering/Resources/Image.h"

#include <ft2build.h>

#include FT_FREETYPE_H

namespace womp
{
    struct Character
    {
        glm::vec2 uvOffset;
        glm::vec2 uvSize;
        glm::ivec2 size;
        glm::ivec2 bearing;
        uint32_t advance;
    };

    class Font
    {
    public:
        friend class WompRenderer;
        explicit Font(Device& deviceRef, const std::string& filepath, int pixelHeight);
        ~Font();

        const Character& GetCharacter(char c) const;
        // nullptr for characters that aren't in the atlas
        [[nodiscard]] const Character* FindCharacter(char c) const;

        int GetPixelHeight() const;

        glm::ivec2 MeasureString(const std::string& text) const;

    private:
        void LoadFont(const std::string& filepath, int pixelHeight);
        void CreateFontAtlas();

        Device& m_device;

        std::unique_ptr<Image> m_fontAtlasImage;
        uint32_t m_atlasBindlessId{0};

        std::unordered_map<char, Character> m_characters;
        int m_pixelHeight;

        std::vector<unsigned char> m_atlasPixels;
        int m_atlasWidth = 0;
        int m_atlasHeight = 0;

        FT_Library m_ftLibrary;
        FT_Face m_ftFace;
    };
}

#endif //FONT_H
