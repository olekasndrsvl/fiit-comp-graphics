#version 330 core
in vec2 texCoord;
in vec3 worldPosition;
in vec3 worldNormal;
uniform sampler2D uTexture;
uniform sampler2D uNormalMap;
uniform bool hasTexture;
uniform bool hasNormalMap;
uniform vec3 diffuse;
uniform vec3 emission;
uniform vec3 lampPositions[12];
out vec4 color;

vec3 surfaceNormal()
{
    vec3 n = normalize(worldNormal);
    if (!hasNormalMap) return n;

    vec3 sampleNormal = texture(uNormalMap, texCoord).rgb * 2.0 - 1.0;


    vec3 dx = dFdx(worldPosition), dy = dFdy(worldPosition);
    vec2 u = dFdx(texCoord), v = dFdy(texCoord);

    float det = u.x * v.y - u.y * v.x;
    if (abs(det) < 1e-12)
        return n;

    vec3 t = (dx * v.y - dy * u.y) / det;
    vec3 b = (dy * u.x - dx * v.x) / det;
    t = normalize(t - n * dot(t, n));
    b = cross(n, t) * sign(dot(cross(n, t), b));
    return normalize(mat3(t, b, n) * sampleNormal);
}

void main()
{
    vec3 albedo = diffuse;
    if (hasTexture) albedo *= texture(uTexture, texCoord).rgb;
    vec3 light = normalize(vec3(-0.75, 0.38, 0.55));
    vec3 n = surfaceNormal();
    float intensity = max(dot(n, light), 0.0);
    vec3 ambient = vec3(0.19, 0.25, 0.43);
    vec3 sunlight = vec3(0.46, 0.30, 0.29);
    vec3 lit = albedo * (ambient + sunlight * intensity) + emission;

    const vec3 lampColor = vec3(2.4, 1.24, 0.34);
    for (int i = 0; i < lampPositions.length(); ++i)
    {
        vec3 toLamp = lampPositions[i] - worldPosition;
        float d2 = dot(toLamp, toLamp);
        if (d2 >= 64.0) continue;
        float d = max(sqrt(d2), 0.001);
        float attenuation = (1.0 - smoothstep(5.0, 8.0, d)) / (1.0 + 0.22*d + 0.20*d2);
        lit += albedo * lampColor * max(dot(n, toLamp / d), 0.0) * attenuation;
    }

    float depth = 1.0 / gl_FragCoord.w;
    float fog = smoothstep(18.0, 85.0, depth);
    color = vec4(mix(lit, vec3(0.13, 0.21, 0.32), fog), 1.0);
}
