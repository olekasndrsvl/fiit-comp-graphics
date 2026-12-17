#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec3 normal;
layout(location = 3) in vec3 instanceOffset;
layout(location = 4) in float instanceYaw;
uniform bool instanced;

out vec3 worldPosition;
uniform float aspect;
uniform vec3 cameraPosition;
uniform vec3 cameraTarget;
uniform vec3 cameraUp;
uniform vec3 offset;
uniform float yaw;
uniform float windTime;
uniform float treeHeight;
out vec2 texCoord;
out vec3 worldNormal;

void main()
{
    texCoord = uv;
    vec3 translation = instanced ? instanceOffset : offset;
    float angle = instanced ? instanceYaw : yaw;
    float c = cos(angle), s = sin(angle);
    mat3 rotation = mat3(c, 0, -s, 0, 1, 0, s, 0, c);
    worldNormal = rotation * normal;
    worldPosition = rotation * position + translation;

    if (treeHeight > 0.0)
    {
        float phase = dot(translation.xz, vec2(0.21, 0.13));
        float wind = 0.035 * sin(1.6 * windTime - phase)
                   + 0.009 * sin(2.9 * windTime - 1.4 * phase);
        vec2 bend = vec2(1.0, 0.35) * wind;
        float h = max(position.y, 0.0) / treeHeight;
        worldPosition.xz += bend * treeHeight * h * h;
        worldNormal.y -= 2.0 * h * dot(bend, worldNormal.xz);
    }

    vec3 forward = normalize(cameraTarget - cameraPosition);
    vec3 right = normalize(cross(forward, cameraUp));
    vec3 up = cross(right, forward);
    mat4 view = mat4(
        right.x, up.x, -forward.x, 0,
        right.y, up.y, -forward.y, 0,
        right.z, up.z, -forward.z, 0,
        -dot(right, cameraPosition), -dot(up, cameraPosition), dot(forward, cameraPosition), 1
    );

    float nearPlane = 0.03;
    float farPlane = 250.0;
    float f = 1.0 / tan(radians(45.0) / 2.0);

    mat4 projection = mat4(
            f / aspect, 0, 0, 0,
            0, f, 0, 0,
            0, 0, -(farPlane + nearPlane) / (farPlane - nearPlane), -1,
            0, 0, -2.0 * farPlane * nearPlane / (farPlane - nearPlane), 0
    );

    gl_Position = projection * view * vec4(worldPosition, 1.0);
}