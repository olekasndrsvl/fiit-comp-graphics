#version 330 core

in vec3 vertexColor;
in vec2 TexCoord;

out vec4 fragmentColor;

uniform sampler2D uTexture;
uniform float colorFactor;

void main()
{
    vec4 textureColor = texture(uTexture, TexCoord);

    vec3 result = mix(
        textureColor.rgb,
        vertexColor,
        colorFactor
    );

    fragmentColor = vec4(result, textureColor.a);
}