#version 330 core
in vec2 texCoord;
in vec3 worldNormal;
in vec3 worldPosition;

uniform sampler2D uTexture;

uniform vec3 lightDirection;
uniform int lightType;
uniform int lightingModel;
uniform vec3 lightPosition;
uniform vec3 lightAmbient;
uniform vec3 lightDiffuse;
uniform vec3 lightSpecular;
uniform float lightIntensity;

uniform vec3 attenuation;
uniform vec3 viewPosition;
uniform float shininess;
out vec4 color;

void main()
{
    vec3 N = normalize(worldNormal);

    vec3 L;
    float distance = 0.0;

    if (lightType == 1)
    {
        // Точечный источник
        vec3 lightDir = lightPosition - worldPosition;

        distance = length(lightDir);
        L = normalize(lightDir);
    }
    else if (lightType == 2)
    {
        // Направленный источник
        L = normalize(-lightDirection);
    }

    vec3 V = normalize(viewPosition - worldPosition);

    vec3 albedo = texture(uTexture, texCoord).rgb;

    float att = 1.0;

    if (lightType == 1)
    {
        att = 1.0 / (
            attenuation.x +
            attenuation.y * distance +
            attenuation.z * distance * distance
        );
    }

    vec3 result = vec3(0.0);

    // Модель Фонга
    if (lightingModel == 4)
    {
        vec3 ambient = albedo * lightAmbient;

        float NdotL = max(dot(N, L), 0.0);

        vec3 diffuse = albedo * lightDiffuse * NdotL;

        vec3 R = reflect(-L, N);

        float RdotV = max(dot(R, V), 0.0);

        float spec = 0.0;

        if (NdotL > 0.0)
            spec = pow(RdotV, shininess);

        vec3 specular = lightSpecular * spec;

        result = ambient + diffuse + specular;
    }
    // Модель Ламберта
    else if (lightingModel == 5)
    {
        float NdotL = max(dot(N, L), 0.0);

        result = albedo * lightDiffuse * NdotL;
    }

    result *= att * lightIntensity;

    color = vec4(result, 1.0);
}
