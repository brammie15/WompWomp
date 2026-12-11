#extension GL_EXT_nonuniform_qualifier : require

// Keep in sync with BindlessSetManager
layout (set = 0, binding = 0) uniform texture2D textures[];
layout (set = 0, binding = 1) uniform sampler samplers[];

#define NEAREST_SAMPLER_ID 0
#define LINEAR_SAMPLER_ID  1

vec4 sampleTexture2D(uint texID, uint samplerID, vec2 uv)
{
    return texture(nonuniformEXT(sampler2D(textures[texID], samplers[samplerID])), uv);
}
