
#version 330 core

in vec2 texCoord;
in vec3 worldNormal;
in vec3 worldPosition;

uniform sampler2D uTexture;

struct Light
{
    int type;
    vec3 position;
    vec3 direction;
    float intensity;
    float cutoff;
    float exponent;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    vec3 attenuation;
};

uniform Light lights[3];
uniform int lightingModel;
uniform vec3 viewPosition;
uniform float shininess;

out vec4 color;

vec3 calculateLight(Light light, vec3 N, vec3 V, vec3 albedo)
{
    vec3 L;
    float distanceToLight = 0.0;
    float att = 1.0;

    if (light.type == 0) // Point light
    {
        vec3 lightDir = light.position - worldPosition;
        distanceToLight = length(lightDir);
        L = normalize(lightDir);

        att = 1.0 / (
            light.attenuation.x +
            light.attenuation.y * distanceToLight +
            light.attenuation.z * distanceToLight * distanceToLight
        );
    }
    else if (light.type == 1) // Directional light
    {
        L = normalize(-light.direction);
    }
    else // Spotlight
    {
        vec3 lightDir = light.position - worldPosition;
        distanceToLight = length(lightDir);
        L = normalize(lightDir);

        float theta = dot(normalize(-lightDir), normalize(light.direction));
        float cutoffCos = cos(radians(light.cutoff));

        float spotEffect = 0.0;

        if (theta >= cutoffCos)
            spotEffect = pow(max(theta, 0.0), light.exponent);

        att = spotEffect / (
            light.attenuation.x +
            light.attenuation.y * distanceToLight +
            light.attenuation.z * distanceToLight * distanceToLight
        );
    }

    float NdotL = max(dot(N, L), 0.0);

    vec3 ambient = albedo * light.ambient;
    vec3 diffuse;
    vec3 specular = vec3(0.0);

    if (lightingModel == 4) // Phong lighting
    {
        diffuse = albedo * light.diffuse * NdotL;

        vec3 R = reflect(-L, N);
        float RdotV = max(dot(R, V), 0.0);

        if (NdotL > 0.0)
            specular = light.specular * pow(RdotV, shininess);
    }
    else if (lightingModel == 5) // Toon shading
    {
        float toonIntensity;

        if (NdotL > 0.75)
            toonIntensity = 1.0;
        else if (NdotL > 0.4)
            toonIntensity = 0.7;
        else if (NdotL > 0.15)
            toonIntensity = 0.4;
        else
            toonIntensity = 0.15;

        diffuse = albedo * light.diffuse * toonIntensity;
    }
    else // Minnaert lighting
    {
        float NdotV = max(dot(N, V), 0.001);
        float NdotLClamped = max(NdotL, 0.001);

        float k = 0.7;

        float minnaertFactor =
            pow(NdotLClamped, k) *
            pow(NdotV, k - 1.0);

        minnaertFactor = clamp(minnaertFactor, 0.0, 1.0);

        diffuse = albedo * light.diffuse * minnaertFactor;
    }

    return (ambient + diffuse + specular) * att * light.intensity;
}

void main()
{
    vec3 N = normalize(worldNormal);
    vec3 V = normalize(viewPosition - worldPosition);
    vec3 albedo = texture(uTexture, texCoord).rgb;

    vec3 result = vec3(0.0);

    for (int i = 0; i < 3; ++i)
    {
        result += calculateLight(lights[i], N, V, albedo);
    }

    color = vec4(result, 1.0);
}
