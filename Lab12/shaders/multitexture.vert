#version 330 core

layout (location = 0) in vec3 aPosition;
layout (location = 2) in vec2 aTexCoord;

out vec2 vTexCoord;

uniform float aspect;

void main()
{
    vTexCoord = aTexCoord;

    // Поворот вокруг оси X
    float angleX = 0.5;
    mat3 rotationX = mat3(
            1.0, 0.0, 0.0,
            0.0, cos(angleX), -sin(angleX),
            0.0, sin(angleX), cos(angleX)
    );

    // Поворот вокруг оси Y
    float angleY = 0.7;
    mat3 rotationY = mat3(
            cos(angleY), 0.0, sin(angleY),
            0.0, 1.0, 0.0,
            -sin(angleY), 0.0, cos(angleY)
    );

    vec3 position = rotationY * rotationX * aPosition;

    // Отодвигаем куб от камеры
    position.z -= 2.5;

    // Перспективная проекция
    float nearPlane = 0.1;
    float farPlane = 100.0;
    float f = 1.5;

    gl_Position = vec4(
            f / aspect * position.x,
            f * position.y,
            ((farPlane + nearPlane) / (nearPlane - farPlane))
            * position.z
            + (2.0 * farPlane * nearPlane)
            / (nearPlane - farPlane),
            -position.z
    );
}
