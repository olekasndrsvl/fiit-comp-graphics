#include <GL/glew.h>
#include <SFML/Window.hpp>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <algorithm>
#include <cmath>
#include <array>
#include <numbers>
#include <cstdlib>
#include <cstddef>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>


struct Vertex {
    float x, y, z,
          r, g, b,
          u, v;
};

enum class Figure
{
    Tetrahedron,
    TexturedCube,
    GradientTexturedCube,
    Circle
};

void checkError()
{
    if (const GLenum error = glGetError())
    {
        std::cerr << "OpenGL error: " << error << '\n';
        std::exit(1);
    }
}

std::string loadFile(const std::string& path)
{
    std::ifstream file(path);
    if (!file)
    {
        std::cerr << "Cannot open file: " << path << '\n';
        std::exit(1);
    }

    std::stringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

GLuint loadTexture(const std::string& path)
{
    GLuint textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_set_flip_vertically_on_load(true);

    int width, height, nrChannels;
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &nrChannels, 0);
    if (data)
    {
        GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB;

        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);

        glGenerateMipmap(GL_TEXTURE_2D);
        stbi_image_free(data);
    }
    else std::cerr << "Failed to load texture: " << path << '\n';

    glBindTexture(GL_TEXTURE_2D, 0);
    return textureID;
}

GLuint createShader(GLenum type, const char* source)
{
    const GLuint shader = glCreateShader(type);
    checkError();

    glShaderSource(shader, 1, &source, nullptr);
    checkError();

    glCompileShader(shader);
    checkError();

    GLint success = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    checkError();

    if (success == GL_FALSE)
    {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::cerr << log << '\n';
        std::exit(1);
    }

    return shader;
}

GLuint buildProgram(const std::string& vsPath, const std::string& fsPath)
{
    const GLuint vs = createShader(GL_VERTEX_SHADER,   loadFile(vsPath).c_str());
    const GLuint fs = createShader(GL_FRAGMENT_SHADER, loadFile(fsPath).c_str());

    const GLuint program = glCreateProgram();
    checkError();

    glAttachShader(program, vs);
    checkError();
    glAttachShader(program, fs);
    checkError();

    glLinkProgram(program);
    checkError();

    GLint success = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    checkError();
    if (success == GL_FALSE)
    {
        char log[1024];
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        std::cerr << log << '\n';
        std::exit(1);
    }

    glDeleteShader(vs);
    checkError();
    glDeleteShader(fs);
    checkError();

    return program;
}

GLuint getProgram(Figure figure, GLuint tetrahedronProgram, GLuint circleProgram, GLuint cubeProgram, GLuint gradientTextureProgram)
{
    switch (figure)
    {
    case Figure::Tetrahedron:
        return tetrahedronProgram;
    case Figure::Circle:
        return circleProgram;
    case Figure::TexturedCube:
        return cubeProgram;
    case Figure::GradientTexturedCube:
        return gradientTextureProgram;
    }
    return tetrahedronProgram;
}

std::vector<Vertex> createVertices(Figure figure)
{
    switch (figure)
    {
    case Figure::Tetrahedron:
    {
        const Vertex a{ 1,  1,  1, 1, 0, 0, 0, 0};
        const Vertex b{-1, -1,  1, 0, 1, 0, 0, 0};
        const Vertex c{-1,  1, -1, 0, 0, 1, 0, 0};
        const Vertex d{ 1, -1, -1, 1, 1, 0, 0, 0};
        return {a, b, c, a, d, b, a, c, d, b, d, c};
    }

    case Figure::GradientTexturedCube:

    case Figure::TexturedCube:
    {
        struct Vec3 { float x, y, z; };

        constexpr float size = 0.5f;

        const std::array<Vec3, 8> positions = {
            Vec3{-size, -size, -size},
            Vec3{ size, -size, -size},
            Vec3{ size,  size, -size},
            Vec3{-size,  size, -size},
            Vec3{-size, -size,  size},
            Vec3{ size, -size,  size},
            Vec3{ size,  size,  size},
            Vec3{-size,  size,  size}
        };

        const std::array<Vec3, 8> colors = {
            Vec3{1.0f, 0.5f, 0.0f}, // 0 — оранжевый
            Vec3{1.0f, 0.0f, 0.0f}, // 1 — красный
            Vec3{1.0f, 1.0f, 0.0f}, // 2 — жёлтый
            Vec3{0.0f, 1.0f, 0.0f}, // 3 — зелёный
            Vec3{0.0f, 0.0f, 1.0f}, // 4 — синий
            Vec3{1.0f, 0.0f, 1.0f}, // 5 — пурпурный
            Vec3{1.0f, 1.0f, 1.0f}, // 6 — белый
            Vec3{0.0f, 1.0f, 1.0f}  // 7 — голубой
        };

        constexpr unsigned int faces[][4] = {
            {4, 5, 6, 7},
            {1, 0, 3, 2},
            {0, 4, 7, 3},
            {5, 1, 2, 6},
            {7, 6, 2, 3},
            {0, 1, 5, 4}
        };

        constexpr float uv[4][2] = {
            {0.0f, 0.0f},
            {1.0f, 0.0f},
            {1.0f, 1.0f},
            {0.0f, 1.0f}
        };

        constexpr int triangleIndices[] = {
            0, 1, 2,
            0, 2, 3
        };

        std::vector<Vertex> vertices;
        vertices.reserve(36);

        for (const auto& face : faces)
        {
            for (const int i : triangleIndices)
            {
                const Vec3& p = positions[face[i]];
                const Vec3& c = colors[face[i]];
                vertices.push_back({
                    p.x, p.y, p.z,
                    c.x, c.y, c.z,
                    uv[i][0], uv[i][1]
                });
            }
        }
        return vertices;
    }

    case Figure::Circle:
    {
        constexpr int segments = 360;
        constexpr float radius = 0.7f;
        std::vector<Vertex> vertices;
        vertices.reserve(segments + 2);

        vertices.push_back({0, 0, 0, 1, 1, 1, 0, 0});

        for (int i = 0; i <= segments; ++i)
        {
            const float hue = static_cast<float>(i % segments) / segments;
            const float h = hue * 6.0f;
            const float t = 1.0f - std::abs(std::fmod(h, 2.0f) - 1.0f);

            float r = 0, g = 0, b = 0;
            switch (static_cast<int>(h))
            {
            case 0: r = 1; g = t; break;
            case 1: r = t; g = 1; break;
            case 2: g = 1; b = t; break;
            case 3: g = t; b = 1; break;
            case 4: r = t; b = 1; break;
            case 5: r = 1; b = t; break;
            }

            const float angle = 2.0f * std::numbers::pi_v<float> * hue;
            vertices.push_back({
                radius * std::cos(angle),
                radius * std::sin(angle),
                0,
                r, g, b,
                0, 0
            });
        }
        return vertices;
    }
    }
    return {};
}

GLenum primitiveFor(Figure figure)
{
    switch (figure)
    {
    case Figure::Tetrahedron:
        return GL_TRIANGLES;
    case Figure::Circle:
        return GL_TRIANGLE_FAN;
    case Figure::GradientTexturedCube:
    case Figure::TexturedCube:
        return GL_TRIANGLES;
    }
    return GL_TRIANGLES;
}

sf::String figureName(Figure figure)
{
    switch (figure)
    {
    case Figure::Tetrahedron:
        return sf::String(U"Тетраэдр");
    case Figure::Circle:
        return sf::String(U"Круг");
    case Figure::GradientTexturedCube:
    case Figure::TexturedCube:
        return sf::String(U"Куб");
    }
    return {};
}

void updateTitle(sf::Window& window, Figure figure)
{
    window.setTitle(figureName(figure));
}
int main()
{
    sf::ContextSettings settings;
    settings.depthBits = 24;
    settings.majorVersion = 3;
    settings.minorVersion = 3;
    settings.attributeFlags = sf::ContextSettings::Core;
    sf::Window window(sf::VideoMode({1000, 750}),
        sf::String(U"Тетраэдр"),
        sf::Style::Default, sf::State::Windowed, settings);
    window.setVerticalSyncEnabled(true);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK)
    {
        std::cerr << "Failed to initialize GLEW\n";
        return 1;
    }
    glGetError();

    const GLuint tetrahedronProgram = buildProgram(
        "shaders/gradient.vert",
        "shaders/gradient.frag"
    );

    const GLuint circleProgram = buildProgram("shaders/circle.vert", "shaders/circle.frag");

    const GLuint cubeProgram = buildProgram("shaders/multitexture.vert", "shaders/multitexture.frag");
    
    const GLuint gradientTextureProgram = buildProgram(
        "shaders/gradientTexture.vert",
        "shaders/gradientTexture.frag"
    );

    const GLuint texture1 = loadTexture("textures/texture1.jpg");
    const GLuint texture2 = loadTexture("textures/texture2.jpg");

    GLuint vao, vbo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, x)));
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, r)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, u)));
    glEnableVertexAttribArray(2);

    glEnable(GL_DEPTH_TEST);
    Figure figure = Figure::Tetrahedron;
    GLsizei vertexCount = 0;

    const auto uploadFigure = [&]
    {
        const std::vector<Vertex> vertices = createVertices(figure);
        vertexCount = static_cast<GLsizei>(vertices.size());
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                     vertices.data(), GL_STATIC_DRAW);
        checkError();
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    };

    uploadFigure();
    updateTitle(window, figure);

    float x = 0, y = 0, z = 0;
    float scaleX = 1, scaleY = 1;
    constexpr float step = 0.1f;
    float mixFactor = 0.5f;
    float colorFactor = 0.0f;
    while (window.isOpen())
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>()) window.close();
            if (const auto* key = event->getIf<sf::Event::KeyPressed>())
            {
                bool figureChanged = false;
                if (key->code == sf::Keyboard::Key::Num1)
                {
                    figure = Figure::Tetrahedron;
                    figureChanged = true;
                }
                else if (key->code == sf::Keyboard::Key::Num2)
                {
                    figure = Figure::GradientTexturedCube;
                    figureChanged = true;
                }
                else if (key->code == sf::Keyboard::Key::Num3)
                {
                    figure = Figure::TexturedCube;
                    figureChanged = true;
                }
                else if (key->code == sf::Keyboard::Key::Num4)
                {
                    figure = Figure::Circle;
                    figureChanged = true;
                }
                if (figureChanged)
                {
                    uploadFigure();
                    updateTitle(window, figure);
                }
                if (key->code == sf::Keyboard::Key::Escape) window.close();
                if (key->code == sf::Keyboard::Key::R)
                {
                    if (figure == Figure::Tetrahedron) x = y = z = 0;
                    if (figure == Figure::Circle) scaleX = scaleY = 1;
                }
                if (figure == Figure::Circle)
                {
                    using Key = sf::Keyboard::Key;
                    if (key->code == Key::A) scaleX -= step;
                    if (key->code == Key::D) scaleX += step;
                    if (key->code == Key::W) scaleY += step;
                    if (key->code == Key::S) scaleY -= step;
                    scaleX = std::clamp(scaleX, 0.1f, 5.0f);
                    scaleY = std::clamp(scaleY, 0.1f, 5.0f);
                }
                if (figure == Figure::Tetrahedron)
                {
                    using Key = sf::Keyboard::Key;
                    if (key->code == Key::A) x -= step;
                    if (key->code == Key::D) x += step;
                    if (key->code == Key::W) y += step;
                    if (key->code == Key::S) y -= step;
                    if (key->code == Key::Q) z -= step;
                    if (key->code == Key::E) z += step;
                    z = std::clamp(z, -80.0f, 2.5f);
                }
                if (figure == Figure::TexturedCube)
                {
                    using Key = sf::Keyboard::Key;
                    if (key->code == Key::A) mixFactor = std::clamp(mixFactor - step, 0.0f, 1.0f);
                    if (key->code == Key::D) mixFactor = std::clamp(mixFactor + step, 0.0f, 1.0f);
                }
                if (figure == Figure::GradientTexturedCube)
                {
                    using Key = sf::Keyboard::Key;
                    if (key->code == Key::A) colorFactor = std::clamp(colorFactor - step, 0.0f, 1.0f);
                    if (key->code == Key::D) colorFactor = std::clamp(colorFactor + step, 0.0f, 1.0f);
                }
            }
        }
        if (!window.isOpen()) break;

        const auto size = window.getSize();
        if (size.x == 0 || size.y == 0) continue;
        glViewport(0, 0, static_cast<int>(size.x), static_cast<int>(size.y));
        const GLuint currentProgram = getProgram(figure, tetrahedronProgram, circleProgram, cubeProgram, gradientTextureProgram);
        glUseProgram(currentProgram);
        checkError();

        if (figure == Figure::Tetrahedron)
        {
            const GLint aspectLocation = glGetUniformLocation(currentProgram, "aspect");
            const GLint offsetLocation = glGetUniformLocation(currentProgram, "offset");
            glUniform1f(aspectLocation, static_cast<float>(size.x) / size.y);
            glUniform3f(offsetLocation, x, y, z);
        }
        if (figure == Figure::Circle)
        {
            glUniform1f(glGetUniformLocation(currentProgram, "aspect"),
                        static_cast<float>(size.x) / size.y);
            glUniform2f(glGetUniformLocation(currentProgram, "scale"), scaleX, scaleY);
        }
        if (figure == Figure::TexturedCube)
        {
            glUniform1f(glGetUniformLocation(currentProgram, "aspect"),
                        static_cast<float>(size.x) / size.y);

            glUniform1f(glGetUniformLocation(currentProgram, "mixFactor"), mixFactor);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, texture1);
            glUniform1i(glGetUniformLocation(currentProgram, "uTexture1"), 0);

            glActiveTexture(GL_TEXTURE1);
            glBindTexture(GL_TEXTURE_2D, texture2);
            glUniform1i(glGetUniformLocation(currentProgram, "uTexture2"), 1);
        }
        if (figure == Figure::GradientTexturedCube)
        {
            glUniform1f(glGetUniformLocation(currentProgram, "aspect"),
                        static_cast<float>(size.x) / size.y);

            glUniform1f(glGetUniformLocation(currentProgram, "colorFactor"),
                        colorFactor);

            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, texture1);

            glUniform1i(glGetUniformLocation(currentProgram, "uTexture"), 0);
        }

        glClearColor(0.07f, 0.08f, 0.11f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glDrawArrays(primitiveFor(figure), 0, vertexCount);
        checkError();
        window.display();
    }
    glDeleteTextures(1, &texture1);
    glDeleteTextures(1, &texture2);
    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
    glDeleteProgram(tetrahedronProgram);
    glDeleteProgram(circleProgram);
    glDeleteProgram(cubeProgram);
    glDeleteProgram(gradientTextureProgram);
}

