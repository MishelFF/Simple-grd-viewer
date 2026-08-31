#version 330 core
in float vDist;
out vec4 fragColor;

uniform float dash;
uniform float dot;
uniform float gap;
uniform vec3 lineColor;

void main()
{
    float period=dash+dot+gap+gap;
    float pos=mod(vDist,period);
    if(pos<dash) fragColor = vec4(lineColor, 1.0);
    else if(pos<(dash+gap)) discard;
    else if(pos<(dash+gap+dot)) fragColor = vec4(lineColor, 1.0);
    else discard;
}