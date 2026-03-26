#version 330 core

in vec2  vUV;
in float vLife;
in float vRadius;

out vec4 FragColor;

void main()
{
    // Distance from quad centre in UV space  (range 0..~1.41)
    float d = length(vUV);

    // Smooth radial falloff  – energy drops to zero at the quad edge
    // This is the implicit "field" each particle contributes.
    float energy = exp(-3.0 * d * d);     // Gaussian-ish blob

    // Discard fragments outside the blob to save fill rate
    if (energy < 0.001) discard;

    // Color encodes the scalar field in R, and a hue hint in GB
    // The threshold pass will read R to decide inside/outside.
    vec3 hotColor  = vec3(1.0, 0.4, 0.05);   // orange/lava core
    vec3 coolColor = vec3(0.1, 0.2, 0.8);    // blue rim
    vec3 col = mix(coolColor, hotColor, vLife);

    FragColor = vec4(col * energy, energy);
}
