#extension GL_EXT_buffer_reference : require

// Mirrors WompRenderer::Sprite (std430, 64 bytes)
struct Sprite {
    vec4 uvRect;    // xy = UV offset, zw = UV size
    vec4 dstRect;   // xy = screen position (pixels), zw = size (pixels)
    vec4 color;     // multiplied with the texture
    float rotation; // radians, around the centre of dstRect
    uint textureId;
    uint samplerId;
    uint _pad;
};

layout (buffer_reference, std430) readonly buffer SpriteBuffer {
    Sprite sprites[];
};

layout (push_constant) uniform PushConstants {
    SpriteBuffer spriteBuffer;
    vec2 screenSize;
} pcs;
