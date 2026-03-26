#version 330 core

layout(points) in;
layout(triangle_strip, max_vertices = 4) out;

in VS_OUT {
    vec3  worldPos;
    float life;
    float radius;
} gs_in[];

out vec2  vUV;
out float vLife;
out float vRadius;

uniform mat4 uView;
uniform mat4 uProj;

void main()
{
    float r    = gs_in[0].radius;
    float life = gs_in[0].life;

    if (life <= 0.0) return;            // skip dead particles

    // Camera-right and camera-up from the view matrix
    vec3 right = vec3(uView[0][0], uView[1][0], uView[2][0]);
    vec3 up    = vec3(uView[0][1], uView[1][1], uView[2][1]);

    vec3 center = gs_in[0].worldPos;

    // Emit a screen-aligned quad (two triangles as a strip)
    vec3 offsets[4];
    offsets[0] = center + (-right - up) * r;   // bottom-left
    offsets[1] = center + ( right - up) * r;   // bottom-right
    offsets[2] = center + (-right + up) * r;   // top-left
    offsets[3] = center + ( right + up) * r;   // top-right

    vec2 uvs[4];
    uvs[0] = vec2(-1.0, -1.0);
    uvs[1] = vec2( 1.0, -1.0);
    uvs[2] = vec2(-1.0,  1.0);
    uvs[3] = vec2( 1.0,  1.0);

    for (int i = 0; i < 4; i++) {
        gl_Position = uProj * uView * vec4(offsets[i], 1.0);
        vUV     = uvs[i];
        vLife   = life;
        vRadius = r;
        EmitVertex();
    }
    EndPrimitive();
}
