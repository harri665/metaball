#version 330 core

in vec2 vUV;
out vec4 FragColor;

uniform sampler2D uFieldTex;    // additive-blended particle field
uniform float     uThreshold;   // metaball iso-surface threshold
uniform float     uSoftness;    // edge softness
uniform vec2      uResolution;

void main()
{
    vec4 field = texture(uFieldTex, vUV);
    float energy = field.a;             // accumulated scalar field

    // Sharp-ish step → the "melting" iso-surface
    float t = smoothstep(uThreshold - uSoftness,
                         uThreshold + uSoftness,
                         energy);

    if (t < 0.001) discard;             // outside the surface

    // Normalise the accumulated colour
    vec3 baseColor = field.rgb / max(energy, 0.001);

    // Rim / edge glow: brighter near the threshold boundary
    float rim = 1.0 - smoothstep(uThreshold, uThreshold + uSoftness * 4.0, energy);
    vec3 rimColor = vec3(1.0, 0.85, 0.3);
    vec3 col = mix(baseColor, rimColor, rim * 0.6);

    // Slight inner glow for depth
    col += vec3(0.15, 0.05, 0.0) * smoothstep(uThreshold + uSoftness * 2.0,
                                                uThreshold + uSoftness * 8.0,
                                                energy);

    FragColor = vec4(col, t);
}
