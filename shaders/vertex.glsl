#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in float len;

uniform mat4 mvp;
out float vDist;

void main()
{
    gl_Position = mvp * vec4(position, 1.0);
    vDist = len;
}