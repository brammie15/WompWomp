#version 460
#extension GL_GOOGLE_include_directive : require

#include "bindless.glsl"
#include "sprite.glsl"

layout (location = 0) in vec2 inUV;
layout (location = 1) flat in uint inSpriteIndex;

layout (location = 0) out vec4 outColor;

void main()
{
    Sprite sprite = pcs.spriteBuffer.sprites[inSpriteIndex];

    // Images are stored top row first, screen space is y up
    vec2 uv = vec2(inUV.x, 1.0 - inUV.y);
    vec4 color = sampleTexture2D(sprite.textureId, sprite.samplerId, uv) * sprite.color;
    if (color.a == 0.0) {
        discard;
    }
    outColor = color;
}
