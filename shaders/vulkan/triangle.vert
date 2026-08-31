#version 450

layout(location = 0) in vec3 position;

layout(binding = 0) uniform UniformBufferObject {
    mat4 mvp;
} ubo;

void main()
{
    gl_Position = ubo.mvp * vec4(position, 1.0);
}