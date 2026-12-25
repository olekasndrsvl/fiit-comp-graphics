#include <GL/glew.h>
#include <SFML/Window.hpp>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <algorithm>
#include "ObjLoader.h"
#include <filesystem>
#include <stdexcept>
#include <cstdlib>
#include <cstddef>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

struct InstanceData
{
    sf::Vector3f position;
    float orbitRadius;
    float orbitSpeed;
    float scale;
    float rotationSpeed;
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
int main(int argc, char** argv) try
{
    if (argc > 0) std::filesystem::current_path(std::filesystem::absolute(argv[0]).parent_path());
    sf::ContextSettings settings;
    settings.depthBits = 24;
    settings.majorVersion = 3;
    settings.minorVersion = 3;
    sf::Window window(sf::VideoMode({800, 800}), "Lab 13",
                      sf::Style::Default, sf::State::Windowed, settings);
    window.setVerticalSyncEnabled(true);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) return 1;
    while (glGetError() != GL_NO_ERROR) {}
    glEnable(GL_DEPTH_TEST);
    glClearColor(.035f, .045f, .105f, 1);

    GLuint program = buildProgram("assets/model.vert", "assets/model.frag");
    glUseProgram(program);
    const GLint cameraPositionLocation = glGetUniformLocation(program, "cameraPosition");
    const GLint cameraRotationLocation = glGetUniformLocation(program, "cameraRotation");
    const GLint aspectLocation = glGetUniformLocation(program, "aspect");
    const GLint timeLocation = glGetUniformLocation(program, "time");
    const GLuint texture = loadTexture("assets/icing.png");
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniform1i(glGetUniformLocation(program, "uTexture"), 0);

    const auto vertices = loadObj("assets/donut.obj");
    GLuint vao, vbo;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size()*sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
    auto attribute = [](GLuint id, int count, size_t offset) {
        glVertexAttribPointer(id, count, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<void*>(offset));
        glEnableVertexAttribArray(id);
    };
    attribute(0, 3, offsetof(Vertex, position));
    attribute(1, 2, offsetof(Vertex, uv));

    const std::vector<InstanceData> instances = {
        { { 0.0f, 0.0f, 0.0f }, 0.0f,  0.0f,  0.28f, 0.5f },
        { { 0.0f, 0.0f, 0.0f }, 0.65f, 0.6f,  0.13f, 2.0f },
        { { 0.0f, 0.0f, 0.0f }, 1.00f, 0.45f,  0.17f, 1.5f },
        { { 0.0f, 0.0f, 0.0f }, 1.25f, 0.4f,  0.12f, 2.5f },
        { { 0.0f, 0.0f, 0.0f }, 1.55f, 0.35f,  0.19f, 1.0f },
        { { 0.0f, 0.0f, 0.0f }, 1.95f, 0.3f,  0.14f, 1.8f },
        { { 0.0f, 0.0f, 0.0f }, 2.15f, 0.25f, 0.11f, 3.0f },
        { { 0.0f, 0.0f, 0.0f }, 2.25f, 0.2f,  0.16f, 1.3f },
        { { 0.0f, 0.0f, 0.0f }, 2.45f, 0.1f, 0.12f, 2.2f }
    };

    GLuint instanceVbo;
    glGenBuffers(1, &instanceVbo);
    glBindBuffer(GL_ARRAY_BUFFER, instanceVbo);

    glBufferData(
        GL_ARRAY_BUFFER,
        instances.size() * sizeof(InstanceData),
        instances.data(),
        GL_STATIC_DRAW
    );

    glVertexAttribPointer(
        2, 3, GL_FLOAT, GL_FALSE,
        sizeof(InstanceData),
        reinterpret_cast<void*>(offsetof(InstanceData, position))
    );

    glEnableVertexAttribArray(2);
    glVertexAttribDivisor(2, 1);

    glVertexAttribPointer(
        3, 4, GL_FLOAT, GL_FALSE,
        sizeof(InstanceData),
        reinterpret_cast<void*>(offsetof(InstanceData, orbitRadius))
    );

    glEnableVertexAttribArray(3);
    glVertexAttribDivisor(3, 1);

    sf::Vector3f cameraPosition(0.0f, 5.0f, 5.0f);
    float cameraSpeed = 3.0f;
    float cameraPitch = 25.0f;
    float cameraYaw = 0.0f;
    float cameraRotationSpeed = 60.0f;

    bool running = true;
    sf::Clock clock;
    sf::Clock deltaClock;

    while (running)
    {
        while (auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                running = false;

            if (auto key = event->getIf<sf::Event::KeyPressed>())
            {
                if (key->code == sf::Keyboard::Key::Escape)
                    running = false;
            }
        }
        
        float deltaTime = deltaClock.restart().asSeconds();
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W))
            cameraPosition.z -= cameraSpeed * deltaTime;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S))
            cameraPosition.z += cameraSpeed * deltaTime;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Q))
            cameraPosition.y += cameraSpeed * deltaTime;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E))
            cameraPosition.y -= cameraSpeed * deltaTime;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A))
            cameraPosition.x -= cameraSpeed * deltaTime;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D))
            cameraPosition.x += cameraSpeed * deltaTime;

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up))
            cameraPitch += cameraRotationSpeed * deltaTime;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down))
            cameraPitch -= cameraRotationSpeed * deltaTime;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))
            cameraYaw -= cameraRotationSpeed * deltaTime;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right))
            cameraYaw += cameraRotationSpeed * deltaTime;

        cameraPitch = std::clamp(cameraPitch, -89.0f, 89.0f);

        const auto [width, height] = window.getSize();
        if (!width || !height)
            continue;
        glViewport(0, 0, width, height);
        glUniform1f(aspectLocation, static_cast<float>(width) / height);
        glUniform1f(timeLocation, clock.getElapsedTime().asSeconds());
        glUniform3f(
            cameraPositionLocation,
            cameraPosition.x,
            cameraPosition.y,
            cameraPosition.z
        );
        glUniform2f(
            cameraRotationLocation,
            cameraPitch,
            cameraYaw
        );

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUniform3f(
            cameraPositionLocation,
            cameraPosition.x,
            cameraPosition.y,
            cameraPosition.z
        );
        glDrawArraysInstanced(
            GL_TRIANGLES,
            0,
            static_cast<GLsizei>(vertices.size()),
            static_cast<GLsizei>(instances.size())
        );
        checkError();
        window.display();
    }
    glDeleteBuffers(1, &vbo);
    glDeleteBuffers(1, &instanceVbo);
    glDeleteVertexArrays(1, &vao);
    glDeleteTextures(1, &texture);
    glDeleteProgram(program);
}
catch (const std::exception& e)
{
    std::cerr << e.what() << '\n';
    return 1;
}
