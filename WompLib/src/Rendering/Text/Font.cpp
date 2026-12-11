#include "Font.h"

#include <ft2build.h>
#include <iostream>

#include FT_FREETYPE_H

womp::Font::Font(Device& deviceRef, const std::string& filepath, int pixelHeight): m_device{deviceRef}, m_pixelHeight{pixelHeight} {
    if (FT_Init_FreeType(&m_ftLibrary) != 0) {
        throw std::runtime_error("Failed to initialize FreeType library");
    }

    if (FT_New_Face(m_ftLibrary, filepath.c_str(), 0, &m_ftFace)) {
        throw std::runtime_error("Failed to load font face");
    }

    FT_Set_Pixel_Sizes(m_ftFace, 0, pixelHeight);

    LoadFont(filepath, pixelHeight);
    CreateFontAtlas();
}

womp::Font::~Font() {

}

const womp::Character& womp::Font::GetCharacter(char c) const {
    return m_characters.at(c);
}

const womp::Character* womp::Font::FindCharacter(char c) const {
    const auto it = m_characters.find(c);
    return it != m_characters.end() ? &it->second : nullptr;
}

int womp::Font::GetPixelHeight() const {
    return m_pixelHeight;
}

void womp::Font::LoadFont(const std::string& filepath, int pixelHeight) {
    int rowHeight = 0;
    m_atlasWidth = 0;

    for (char c = 32; c <= 126; c++) {
        if (FT_Load_Char(m_ftFace, c, FT_LOAD_RENDER)) {
            std::cerr << "Warning: Could not load char " << c << std::endl;
            continue;
        }

        m_atlasWidth += m_ftFace->glyph->bitmap.width + 1;  // 1 px padding
        rowHeight = std::max(rowHeight, (int)m_ftFace->glyph->bitmap.rows);
    }
    m_atlasHeight = rowHeight;

    m_atlasPixels.resize(m_atlasWidth * m_atlasHeight * 4, 0);

    // Second pass: copy bitmaps to atlas and store character info
    int xOffset = 0;
    for (char c = 32; c <= 126; c++) {
        if (FT_Load_Char(m_ftFace, c, FT_LOAD_RENDER)) continue;

        FT_Bitmap& bmp = m_ftFace->glyph->bitmap;

        for (int y = 0; y < bmp.rows; y++) {
            for (int x = 0; x < bmp.width; x++) {
                int atlasIndex = ((y * m_atlasWidth) + (xOffset + x)) * 4;
                unsigned char alpha = bmp.buffer[y * bmp.pitch + x];

                m_atlasPixels[atlasIndex + 0] = 255;   // R
                m_atlasPixels[atlasIndex + 1] = 255;   // G
                m_atlasPixels[atlasIndex + 2] = 255;   // B
                m_atlasPixels[atlasIndex + 3] = alpha; // A
            }
        }

        Character ch;
        ch.uvOffset = glm::vec2((float)xOffset / m_atlasWidth, 0.0f);
        ch.uvSize = glm::vec2((float)bmp.width / m_atlasWidth, (float)bmp.rows / m_atlasHeight);
        ch.size = glm::ivec2(bmp.width, bmp.rows);
        ch.bearing = glm::ivec2(m_ftFace->glyph->bitmap_left, m_ftFace->glyph->bitmap_top);
        ch.advance = m_ftFace->glyph->advance.x >> 6; // Convert from 1/64th pixels

        m_characters[c] = ch;

        xOffset += bmp.width + 1;
    }
}

void womp::Font::CreateFontAtlas() {
    m_fontAtlasImage = std::make_unique<Image>(
        m_device,
        VkExtent2D{static_cast<uint32_t>(m_atlasWidth), static_cast<uint32_t>(m_atlasHeight)},
        VK_FORMAT_R8G8B8A8_UNORM,
        m_atlasPixels.data());
    m_fontAtlasImage->setName("Font Atlas Image");
}

glm::ivec2 womp::Font::MeasureString(const std::string& text) const {
    int width = 0;
    int height = 0;

    for (char c : text) {
        const Character* ch = FindCharacter(c);
        if (!ch) {
            continue;
        }
        width += static_cast<int>(ch->advance);
        height = std::max(height, ch->size.y);
    }

    return {width, height};
}