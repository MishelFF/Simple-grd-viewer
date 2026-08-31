#version 330 core
in float vValue;
out vec4 fragColor;

uniform float minVal;
uniform float maxVal;
uniform int levelCount;  

const vec3 palette[20] = vec3[](
    vec3(0.2, 0.0, 0.4),   
    vec3(0.1, 0.0, 0.6),   
    vec3(0.0, 0.2, 0.8),   
    vec3(0.0, 0.4, 0.9),   

    vec3(0.0, 0.6, 0.9),   
    vec3(0.0, 0.7, 0.8),   
    vec3(0.0, 0.8, 0.6),   
    vec3(0.1, 0.8, 0.4),   

    vec3(0.2, 0.8, 0.2),   
    vec3(0.4, 0.8, 0.1),   
    vec3(0.6, 0.8, 0.0),   
    vec3(0.8, 0.8, 0.0),   

    vec3(0.9, 0.7, 0.0),   
    vec3(0.9, 0.6, 0.0),   
    vec3(0.9, 0.4, 0.0),   
    vec3(0.9, 0.3, 0.0),   

    vec3(0.8, 0.0, 0.0),   
    vec3(0.7, 0.0, 0.1),   
    vec3(0.6, 0.0, 0.2),   
    vec3(0.5, 0.0, 0.3)    
);

void main()
{
     float t = clamp((vValue - minVal) / (maxVal - minVal), 0.0, 0.999);
    int level = int(floor(t * float(levelCount)));
    int index=level%20;
    fragColor = vec4(palette[index], 1.0);
}