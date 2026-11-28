#version 330 core

in vec4 vColor;

uniform int uIsPoint;

out vec4 FragColor;

void main()
{
    if (uIsPoint != 0)
    {
        vec2 centered = gl_PointCoord - vec2(0.5);
        float distSq = dot(centered, centered);
        if (distSq > 0.25)
        discard;

        // Subtle dark rim around each 3D point for contrast
        float rim = smoothstep(0.17, 0.25, distSq);
        vec3 col = mix(vColor.rgb, vColor.rgb * 0.35, rim);
        FragColor = vec4(col, vColor.a);
    }
    else
    {
        FragColor = vColor;
    }
}