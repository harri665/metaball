#version 330 core

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aVel;
layout(location = 2) in float aLife;

out VS_OUT {
    vec3  worldPos;
    float life;
    float radius;
} vs_out;

uniform mat4 uView;
uniform mat4 uProj;

void main()
{
    vs_out.worldPos = aPos;
    vs_out.life     = aLife;
    vs_out.radius   = mix(0.08, 0.25, aLife);   // dying particles shrink

    gl_Position = uProj * uView * vec4(aPos, 1.0);
}
