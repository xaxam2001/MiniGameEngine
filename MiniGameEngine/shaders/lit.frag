#version 330 core

in vec3 vWorldPos;
in vec3 vNormal;
in vec4 vColor;
in vec2 vUV;

uniform sampler2D uTexture;
uniform int uUseTexture;

uniform vec3 uLightDir;
uniform vec3 uViewPos;
uniform float uAlpha;
uniform int uDoubleSided;

out vec4 FragColor;

void main()
{
    vec3 N = normalize(vNormal);
    vec3 baseColor = vColor.rgb;
    if (uUseTexture != 0)
        baseColor *= texture(uTexture, vUV).rgb;

    if (!gl_FrontFacing)
    {
        if (uDoubleSided != 0)
        {
            N = -N;
        }
        else
        {
            // Tint backfaces slightly darker/warmer to spot reversed winding easily
            N = -N;
            baseColor = mix(baseColor, vec3(0.6, 0.15, 0.15), 0.55);
        }
    }

    vec3 L = normalize(-uLightDir);
    vec3 V = normalize(uViewPos - vWorldPos);
    vec3 H = normalize(L + V);

    // Subtle hemisphere-style ambient + directional diffuse + crisp specular
    float hemi = 0.5 * N.y + 0.5;
    vec3 ambient = mix(vec3(0.18, 0.19, 0.24), vec3(0.32, 0.34, 0.38), hemi) * baseColor;

    float diff = max(dot(N, L), 0.0);
    vec3 diffuse = diff * baseColor * 0.85;

    float spec = pow(max(dot(N, H), 0.0), 32.0);
    vec3 specular = vec3(0.25) * spec;

    vec3 color = ambient + diffuse + specular;
    FragColor = vec4(color, vColor.a * uAlpha);
}