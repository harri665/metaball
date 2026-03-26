#version 330 core

// Full-screen triangle (no VBO needed – use glDrawArrays(GL_TRIANGLES, 0, 3))
out vec2 vUV;

void main()
{
    // Generates a triangle that covers the whole screen:
    //   id 0 → (-1,-1)   id 1 → (3,-1)   id 2 → (-1,3)
    float x = float((gl_VertexID & 1) << 2) - 1.0;
    float y = float((gl_VertexID & 2) << 1) - 1.0;
    vUV = vec2(x, y) * 0.5 + 0.5;
    gl_Position = vec4(x, y, 0.0, 1.0);
}
