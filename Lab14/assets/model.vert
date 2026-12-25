#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec3 normal;

uniform vec3 offset;
uniform float aspect;
out vec2 texCoord;
out vec3 worldNormal;
out vec3 worldPosition;

void main()
{
    texCoord = uv;

    mat4 model = mat4(
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        offset, 1
    );

    vec4 vertex = model * vec4(position, 1.0);

    worldPosition = vertex.xyz;
    worldNormal = normalize(mat3(transpose(inverse(model))) * normal);

    float distanceZ = max(6.35, 8.5 / aspect);
    mat4 view = mat4(
        1, 0, 0, 0,
        0, 0.8, 0.6, 0,
        0, -0.6, 0.8, 0,
        0, -0.38, -distanceZ, 1
    );

    float nearPlane = 0.1;
    float farPlane = 100.0;
    float f = 1.0 / tan(radians(45.0) / 2.0);

    mat4 projection = mat4(
        f / aspect, 0, 0, 0,
        0, f, 0, 0,
        0, 0, -(farPlane + nearPlane) / (farPlane - nearPlane), -1,
        0, 0, -2.0 * farPlane * nearPlane / (farPlane - nearPlane), 0
    );

    gl_Position = projection * view * vertex;
}
