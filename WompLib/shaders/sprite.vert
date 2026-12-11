#version 460
#extension GL_GOOGLE_include_directive : require

#include "sprite.glsl"

layout (location = 0) out vec2 outUV;
layout (location = 1) flat out uint outSpriteIndex;

// Two triangles, no vertex buffer
const vec2 QUAD_CORNERS[6] = vec2[](
    vec2(0.0, 0.0), vec2(1.0, 0.0), vec2(1.0, 1.0),
    vec2(1.0, 1.0), vec2(0.0, 1.0), vec2(0.0, 0.0)
);

void main()
{
    Sprite sprite = pcs.spriteBuffer.sprites[gl_InstanceIndex];
    vec2 corner = QUAD_CORNERS[gl_VertexIndex];

    // Rotate around the centre of the destination rect
    vec2 halfSize = sprite.dstRect.zw * 0.5;
    vec2 local = corner * sprite.dstRect.zw - halfSize;
    float c = cos(sprite.rotation);
    float s = sin(sprite.rotation);
    vec2 rotated = vec2(local.x * c - local.y * s, local.x * s + local.y * c);
    vec2 screenPos = sprite.dstRect.xy + halfSize + rotated;

    // Pixels to NDC, origin bottom left, y up
    vec2 clipPos = (screenPos / pcs.screenSize) * 2.0 - 1.0;
    clipPos.y = -clipPos.y;
    gl_Position = vec4(clipPos, 0.0, 1.0);

    outUV = sprite.uvRect.xy + corner * sprite.uvRect.zw;
    outSpriteIndex = gl_InstanceIndex;
}
