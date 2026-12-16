#version 330 core
layout(location = 0) in vec3 position;
layout(location = 1) in vec2 uv;
out vec2 texCoord;

void main()
{
    float angle = radians(45.0);
    float c = cos(angle);
    float s = sin(angle);
    float y = c * position.y - s * position.z;
    float z = s * position.y + c * position.z;
    gl_Position = vec4(0.85 * vec3(position.x, y, -z), 1.0);
    texCoord = uv;
}
