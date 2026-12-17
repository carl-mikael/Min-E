out vec3 world_pos;
out vec3 normal;
out vec2 uv;
flat out uint texture_idx;

// layout(location = ATTR_POS) in vec4 pos;
layout(location = ATTR_POS) in vec3 vpos;
layout(location = ATTR_NORMAL) in vec3 vnormal;
layout(location = ATTR_UV) in vec2 auv;

layout(std140, binding = BLOCK_CAMERA) uniform Camera {
    mat4 projection;
    mat4 view;
};

layout(std140, binding = BLOCK_TRANSFORMS) uniform Transforms {
    mat4 transforms[UBO_MAX_SIZE / MAT4_SIZE];
};

layout(std140, binding = BLOCK_TEXTURE_MAP) uniform TextureMap {
    uvec4 texture_map[MAX_TEXTURE_LAYERS];
};

void main()
{
    // gl_Position = projection * view * model * pos;
    gl_Position = projection * view * transforms[gl_DrawID] * vec4(vpos, 1.0);
    world_pos = vec3(transforms[gl_DrawID] * vec4(vpos, 1.0));
    normal = vnormal;
    uv = auv;
    texture_idx = (texture_map[gl_DrawID >> 2][gl_DrawID % 4]);
}
