#version 330 core
in vec2 texCoord;
in vec3 worldNormal;
uniform sampler2D uTexture;
out vec4 color;

void main()
{
    vec3 n = normalize(worldNormal);
    vec3 light = normalize(vec3(-0.65, 1.0, 0.55));
    float diffuse = max(dot(n, light), 0.0);
    vec3 albedo = texture(uTexture, texCoord).rgb;
    color = vec4(albedo * (0.36 + 0.76 * diffuse), 1.0);
}
