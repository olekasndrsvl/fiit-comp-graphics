
#version 330 core

layout(location = 0) in vec3 position;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec3 instancePosition;
layout(location = 3) in vec4 instanceParams;

out vec2 texCoord;

uniform vec2 cameraRotation;
uniform float aspect;
uniform float time;
uniform vec3 cameraPosition;

void main()
{
    texCoord = uv;
    float orbitRadius = instanceParams.x;
    float orbitSpeed = instanceParams.y;
    float scale = instanceParams.z;
    float rotationSpeed = instanceParams.w;

    float orbitAngle = time * orbitSpeed
                     + float(gl_InstanceID) * 0.8;

    float selfAngle = time * rotationSpeed;
    mat4 selfRotation = mat4(
         cos(selfAngle), 0, -sin(selfAngle), 0,
         0, 1,  0, 0,
         sin(selfAngle), 0,  cos(selfAngle), 0,
         0, 0,  0, 1
    );

    float tilt = radians(35.0);
    mat4 model = mat4(
        1,  0,  0,  0,
        0, cos(tilt), sin(tilt),  0,
        0, -sin(tilt), cos(tilt), 0,
        0,  0,  0,  1
    );

    vec4 localPosition =
        selfRotation * vec4(position * scale, 1.0);
    vec3 orbitOffset = vec3(
        orbitRadius * cos(orbitAngle),
        0.0,
        orbitRadius * sin(orbitAngle)
    );
    vec3 orbitPosition = instancePosition + orbitOffset;
    vec4 modelPosition = model * localPosition;
    modelPosition.xyz += orbitPosition;

    // Камера
    float distanceZ = 5.0 * max(1.0, 1.0 / aspect);

    float pitch = radians(cameraRotation.x);
    float yaw = radians(cameraRotation.y);

    mat4 rotationX = mat4(
        1, 0, 0, 0,
        0, cos(pitch), sin(pitch), 0,
        0, -sin(pitch), cos(pitch), 0,
        0, 0, 0, 1
    );

    mat4 rotationY = mat4(
        cos(yaw), 0, -sin(yaw), 0,
        0, 1, 0, 0,
        sin(yaw), 0, cos(yaw), 0,
        0, 0, 0, 1
    );

    mat4 viewRotation = rotationY * rotationX;
   
    mat4 viewTranslation = mat4(
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        -cameraPosition.x,
        -cameraPosition.y,
        -(distanceZ + cameraPosition.z),
        1
    );

    mat4 view = viewRotation * viewTranslation;

    float nearPlane = 0.1;
    float farPlane = 100.0;
    float f = 1.0 / tan(radians(45.0) / 2.0);

    mat4 projection = mat4(
        f / aspect, 0, 0, 0,
        0, f, 0, 0,
        0, 0, -(farPlane + nearPlane) / (farPlane - nearPlane), -1,
        0, 0, -2.0 * farPlane * nearPlane / (farPlane - nearPlane), 0
    );

gl_Position = projection * view * modelPosition;
}
