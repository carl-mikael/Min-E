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
    // Just a number out my ass. @TODO: Build the number needed at runtime
    mat4 transforms[UBO_MAX_SIZE / MAT4_SIZE / 2];
};

layout(std140, binding = BLOCK_TRANSFORM_MAP) uniform TransformMap {
    // Just a number out my ass. @TODO: Build the number needed at runtime
    uvec4 transform_map[UBO_MAX_SIZE / MAT4_SIZE];
};

layout(std140, binding = BLOCK_MESH_MAP) uniform MeshMap {
    // Just a number out my ass. @TODO: Build the number needed at runtime
    uvec4 mesh_map[UBO_MAX_SIZE / MAT4_SIZE / 2];
};

layout(std140, binding = BLOCK_TEXTURE_MAP) uniform TextureMap {
    uvec4 texture_map[MAX_TEXTURE_LAYERS];
};

void main()
{
    uint instanceID = mesh_map[gl_DrawID >> 2][gl_DrawID % 4];
    uint transform_idx = transform_map[instanceID >> 2][instanceID % 4];
    mat4 transform = transforms[transform_idx];
    gl_Position = projection * view * transform * vec4(vpos, 1.0);

    // Used for light dir
    world_pos = vec3(transform * vec4(vpos, 1.0));

    normal = vnormal;
    uv = auv;

    texture_idx = (texture_map[instanceID >> 2][instanceID % 4]);
}
