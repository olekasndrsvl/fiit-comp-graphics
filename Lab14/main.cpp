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
    else throw std::runtime_error("Cannot load " + path);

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

struct Object
{
    GLuint vao, vbo, texture;
    GLsizei vertexCount;
    sf::Vector3f offset;
};

Object loadObject(const std::string& model, const std::string& texture, sf::Vector3f offset)
{
    const auto vertices = loadObj("assets/" + model + ".obj");
    Object object{};
    object.offset = offset;
    object.vertexCount = static_cast<GLsizei>(vertices.size());
    object.texture = loadTexture("assets/" + texture + ".png");
    glGenVertexArrays(1, &object.vao);
    glBindVertexArray(object.vao);
    glGenBuffers(1, &object.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, object.vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size()*sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
    auto attribute = [](GLuint id, int count, size_t offset) {
        glVertexAttribPointer(id, count, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<void*>(offset));
        glEnableVertexAttribArray(id);
    };
    attribute(0, 3, offsetof(Vertex, position));
    attribute(1, 2, offsetof(Vertex, uv));
    attribute(2, 3, offsetof(Vertex, normal));
    return object;
}
int main(int argc, char** argv) try
{
    if (argc > 0) std::filesystem::current_path(std::filesystem::absolute(argv[0]).parent_path());
    sf::ContextSettings settings;
    settings.depthBits = 24;
    settings.majorVersion = 3;
    settings.minorVersion = 3;
    sf::Window window(sf::VideoMode({1152, 768}), "Lab 14",
                      sf::Style::Default, sf::State::Windowed, settings);
    window.setVerticalSyncEnabled(true);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) return 1;
    while (glGetError() != GL_NO_ERROR) {}
    glEnable(GL_DEPTH_TEST);
    glClearColor(.09f, .14f, .19f, 1);

    GLuint program = buildProgram("assets/model.vert", "assets/model.frag");
    glUseProgram(program);
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(glGetUniformLocation(program, "uTexture"), 0);

    const GLint offsetLocation = 
        glGetUniformLocation(program, "offset");
    const GLint aspectLocation = 
        glGetUniformLocation(program, "aspect");

    const GLint lightDirectionLocation =
        glGetUniformLocation(program, "lightDirection");
    const GLint lightTypeLocation =
        glGetUniformLocation(program, "lightType");
    const GLint lightingModelLocation =
        glGetUniformLocation(program, "lightingModel");
    const GLint lightIntensityLocation =
        glGetUniformLocation(program, "lightIntensity");
    const GLint lightPositionLocation =
        glGetUniformLocation(program, "lightPosition");
    const GLint lightAmbientLocation =
        glGetUniformLocation(program, "lightAmbient");
    const GLint lightDiffuseLocation =
        glGetUniformLocation(program, "lightDiffuse");
    const GLint lightSpecularLocation =
        glGetUniformLocation(program, "lightSpecular");
    const GLint attenuationLocation =
        glGetUniformLocation(program, "attenuation");
    const GLint viewPositionLocation =
        glGetUniformLocation(program, "viewPosition");
    const GLint shininessLocation =
        glGetUniformLocation(program, "shininess");


    const Object scene[] = {
        loadObject("table",  "table",  {0, 0, 0}),
        loadObject("plate",  "plate",  {-0.55f, 0, 0.6f}),
        loadObject("donut",  "icing",  {-0.55f, 0.41f, 0.6f}),
        loadObject("mug",    "mug",    {1.15f, 0, -0.65f}),
        loadObject("coffee", "coffee", {1.15f, 0, -0.65f}),
        loadObject("orange", "orange", {1.55f, 0, 0.95f}),
        loadObject("vase",   "vase",   {-1.65f, 0, -1.25f})
    };

    // Направленный источник
    sf::Vector3f lightDirection(1.0f, -1.0f, 0.0f);
    int activeLight = 1;// точечный источник

    sf::Vector3f lightPosition(0.0f, 3.0f, 2.0f);
    const float lightSpeed = 0.15f;

    float lightIntensity = 1.0f;
    const float intensityStep = 0.1f;
    int lightingModel = 4; // Фонг
    bool running = true;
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

                switch (key->code)
                {
                case sf::Keyboard::Key::Num1:
                    activeLight = 1;
                    break;
                case sf::Keyboard::Key::Num2:
                    activeLight = 2;
                    break;
                case sf::Keyboard::Key::Num4:
                    lightingModel = 4;
                    break;
                case sf::Keyboard::Key::Num5:
                    lightingModel = 5;
                    break;
                case sf::Keyboard::Key::A:
                    lightPosition.x -= lightSpeed;
                    break;
                case sf::Keyboard::Key::D:
                    lightPosition.x += lightSpeed;
                    break;
                case sf::Keyboard::Key::Q:
                    lightPosition.y -= lightSpeed;
                    break;
                case sf::Keyboard::Key::E:
                    lightPosition.y += lightSpeed;
                    break;
                case sf::Keyboard::Key::W:
                    lightPosition.z -= lightSpeed;
                    break;
                case sf::Keyboard::Key::S:
                    lightPosition.z += lightSpeed;
                    break;
                case sf::Keyboard::Key::Up:
                    lightIntensity += intensityStep;
                    break;
                case sf::Keyboard::Key::Down:
                    lightIntensity = std::max(0.0f, lightIntensity - intensityStep);
                    break;
                default:
                    break;
                }
            }
        }

        const auto [width, height] = window.getSize();
        if (!width || !height) continue;

        float aspect = static_cast<float>(width) / height;
        glViewport(0, 0, width, height);
        glUniform1f(aspectLocation, aspect);
        float distanceZ = std::max(6.35f, 8.5f / aspect);
        float cameraY = 0.304f - 0.6f * distanceZ;
        float cameraZ = 0.228f + 0.8f * distanceZ;
        glUniform3f(viewPositionLocation, 0.0f, cameraY, cameraZ);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        for (const Object& object : scene)
        {
            glBindVertexArray(object.vao);
            glBindTexture(GL_TEXTURE_2D, object.texture);
            
            glUniform3f(offsetLocation, object.offset.x, object.offset.y, object.offset.z);

            glUniform1f(lightIntensityLocation, lightIntensity);
            glUniform1i(lightingModelLocation, lightingModel);
            glUniform3f(lightPositionLocation, 0.0f, 3.0f, 2.0f);
            glUniform3f(lightAmbientLocation, 0.15f, 0.15f, 0.15f);
            glUniform3f(lightDiffuseLocation, 1.0f, 1.0f, 1.0f);
            glUniform3f(lightSpecularLocation, 0.8f, 0.8f, 0.8f);
            glUniform3f(attenuationLocation, 1.0f, 0.09f, 0.032f);
            glUniform1f(shininessLocation, 32.0f);
            glUniform1i(lightTypeLocation, activeLight);

            glUniform3f(
                lightDirectionLocation,
                lightDirection.x,
                lightDirection.y,
                lightDirection.z
            );
            glUniform3f(
                lightPositionLocation,
                lightPosition.x,
                lightPosition.y,
                lightPosition.z
            );
            
            glDrawArrays(GL_TRIANGLES, 0, object.vertexCount);
        }
        checkError();
        window.display();
    }

    for (const Object& object : scene)
    {
        glDeleteBuffers(1, &object.vbo);
        glDeleteVertexArrays(1, &object.vao);
        glDeleteTextures(1, &object.texture);
    }
    glDeleteProgram(program);
}
catch (const std::exception& e)
{
    std::cerr << e.what() << '\n';
    return 1;
}
