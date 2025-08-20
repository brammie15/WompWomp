#include "Font.h"

#include <ft2build.h>
#include <iostream>

#include "Descriptors/DescriptorWriter.h"

#include FT_FREETYPE_H

womp::Font::Font(Device& deviceRef, DescriptorPool& pool,const std::string& filepath, int pixelHeight): m_device{deviceRef}, m_pixelHeight{pixelHeight}, m_descriptorPool{pool} {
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

VkDescriptorSet womp::Font::GetTextureDescriptorSet() const {
    return m_descriptorSet;
}

int womp::Font::GetPixelHeight() const {
    return m_pixelHeight;
}

void womp::Font::LoadFont(const std::string& filepath, int pixelHeight) {
    // Load glyphs for ASCII 32-126, calculate atlas width/height as a single row

    int rowHeight = 0;
    m_atlasWidth = 0;

    // First pass: compute atlas size
    for (char c = 32; c <= 126; c++) {
        if (FT_Load_Char(m_ftFace, c, FT_LOAD_RENDER)) {
            std::cerr << "Warning: Could not load char " << c << std::endl;
            continue;
        }

        m_atlasWidth += m_ftFace->glyph->bitmap.width + 1;  // 1 px padding
        rowHeight = std::max(rowHeight, (int)m_ftFace->glyph->bitmap.rows);
    }
    m_atlasHeight = rowHeight;

    // Allocate atlas bitmap
    m_atlasPixels.resize(m_atlasWidth * m_atlasHeight, 0);

    // Second pass: copy bitmaps to atlas and store character info
    int xOffset = 0;
    for (char c = 32; c <= 126; c++) {
        if (FT_Load_Char(m_ftFace, c, FT_LOAD_RENDER)) continue;

        FT_Bitmap& bmp = m_ftFace->glyph->bitmap;

        // Copy glyph bitmap into atlas
        for (int y = 0; y < bmp.rows; y++) {
            for (int x = 0; x < bmp.width; x++) {
                int atlasIndex = (y * m_atlasWidth) + (xOffset + x);
                m_atlasPixels[atlasIndex] = bmp.buffer[y * bmp.pitch + x];
            }
        }

        // Store character info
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
    m_fontAtlasImage = std::make_unique<Image>( m_device, VkExtent2D(m_atlasWidth, m_atlasHeight),
                                          VK_FORMAT_R8_UNORM, VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
                                          VMA_MEMORY_USAGE_GPU_ONLY, true, true
    );
    m_fontAtlasImage->setName("Font Atlas Image");
    // Create staging buffer and copy atlasPixels
    VkDeviceSize imageSize = m_atlasWidth * m_atlasHeight * sizeof(unsigned char);

    Buffer stagingBuffer(m_device, imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VMA_MEMORY_USAGE_CPU_ONLY, true);

    stagingBuffer.copyTo(m_atlasPixels.data(), imageSize);

    VkCommandBuffer commandBuffer = m_device.beginSingleTimeCommands();

    m_fontAtlasImage->TransitionImageLayout(commandBuffer,  VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT,
                                           VK_PIPELINE_STAGE_TRANSFER_BIT);

    stagingBuffer.copyToImage(commandBuffer, *m_fontAtlasImage, VkExtent2D(m_atlasWidth, m_atlasHeight));

    m_fontAtlasImage->TransitionImageLayout(commandBuffer, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                                           VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);


    m_device.endSingleTimeCommands(commandBuffer);

    auto descriptorSetLayoutBuilder = DescriptorSetLayout::Builder(m_device);
    descriptorSetLayoutBuilder.addBinding(0, VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, VK_SHADER_STAGE_FRAGMENT_BIT);
    auto actualLayout = descriptorSetLayoutBuilder.build();

    auto imageInfo = m_fontAtlasImage->descriptorInfo();

    DescriptorWriter writer(*actualLayout, m_descriptorPool);
    writer.writeImage(0, &imageInfo);
    writer.build(m_descriptorSet);
}

glm::ivec2 womp::Font::MeasureString(const std::string& text) const {
    int width = 0;
    int height = 0;

    for (char c : text) {
        const auto& ch = GetCharacter(c);
        width += ch.advance;   // already in pixels if you shifted correctly
        height = std::max(height, ch.size.y);  // tallest glyph
    }

    return {width, height};
}