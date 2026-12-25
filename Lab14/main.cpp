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
#include <cmath>

enum class LightType
{
    Point = 0,
    Directional = 1,
    Spot = 2
};

enum class LightingModel
{
    Phong = 4,
    Toon = 5,
    Minnaert = 6
};

struct Light
{
    LightType type;

    sf::Vector3f position;
    sf::Vector3f direction;

    float intensity;
    float cutoff;
    float exponent;

    sf::Vector3f ambient;
    sf::Vector3f diffuse;
    sf::Vector3f specular;
    sf::Vector3f attenuation;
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
    LightingModel lightingModel = LightingModel::Phong;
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

struct LightUniformLocations
{
    GLint type;
    GLint position;
    GLint direction;
    GLint intensity;
    GLint cutoff;
    GLint exponent;
    GLint ambient;
    GLint diffuse;
    GLint specular;
    GLint attenuation;
};

LightUniformLocations getLightUniformLocations(GLuint program, int index)
{
    std::string prefix =
        "lights[" + std::to_string(index) + "].";

    return {
        glGetUniformLocation(program, (prefix + "type").c_str()),
        glGetUniformLocation(program, (prefix + "position").c_str()),
        glGetUniformLocation(program, (prefix + "direction").c_str()),
        glGetUniformLocation(program, (prefix + "intensity").c_str()),
        glGetUniformLocation(program, (prefix + "cutoff").c_str()),
        glGetUniformLocation(program, (prefix + "exponent").c_str()),
        glGetUniformLocation(program, (prefix + "ambient").c_str()),
        glGetUniformLocation(program, (prefix + "diffuse").c_str()),
        glGetUniformLocation(program, (prefix + "specular").c_str()),
        glGetUniformLocation(program, (prefix + "attenuation").c_str())
    };
}

void uploadLight(const Light& light, const LightUniformLocations& locations)
{
    GLint type = 0;

    switch (light.type)
    {
    case LightType::Point:
        type = 0;
        break;

    case LightType::Directional:
        type = 1;
        break;

    case LightType::Spot:
        type = 2;
        break;
    }

    glUniform1i(locations.type, type);

    glUniform3f(
        locations.position,
        light.position.x,
        light.position.y,
        light.position.z
    );

    glUniform3f(
        locations.direction,
        light.direction.x,
        light.direction.y,
        light.direction.z
    );

    glUniform1f(locations.intensity, light.intensity);
    glUniform1f(locations.cutoff, light.cutoff);
    glUniform1f(locations.exponent, light.exponent);

    glUniform3f(
        locations.ambient,
        light.ambient.x,
        light.ambient.y,
        light.ambient.z
    );

    glUniform3f(
        locations.diffuse,
        light.diffuse.x,
        light.diffuse.y,
        light.diffuse.z
    );

    glUniform3f(
        locations.specular,
        light.specular.x,
        light.specular.y,
        light.specular.z
    );

    glUniform3f(
        locations.attenuation,
        light.attenuation.x,
        light.attenuation.y,
        light.attenuation.z
    );
}

sf::Vector3f normalizeDirection(const sf::Vector3f& direction)
{
    float length = std::sqrt(
        direction.x * direction.x +
        direction.y * direction.y +
        direction.z * direction.z
    );

    if (length == 0.0f)
        return { 0.0f, -1.0f, 0.0f };

    return {
        direction.x / length,
        direction.y / length,
        direction.z / length
    };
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

    const GLint lightingModelLocation =
        glGetUniformLocation(program, "lightingModel");
    const GLint viewPositionLocation =
        glGetUniformLocation(program, "viewPosition");
    const GLint shininessLocation =
        glGetUniformLocation(program, "shininess");
    LightUniformLocations lightLocations[3];

    for (int i = 0; i < 3; ++i)
    {
        lightLocations[i] = getLightUniformLocations(program, i);
    }

    Object scene[] = {
        loadObject("table",  "table",  {0, 0, 0}),
        loadObject("plate",  "plate",  {-0.55f, 0, 0.6f}),
        loadObject("donut",  "icing",  {-0.55f, 0.41f, 0.6f}),
        loadObject("mug",    "mug",    {1.15f, 0, -0.65f}),
        loadObject("coffee", "coffee", {1.15f, 0, -0.65f}),
        loadObject("orange", "orange", {1.55f, 0, 0.95f}),
        loadObject("vase",   "vase",   {-1.65f, 0, -1.25f})
    };

    scene[0].lightingModel = LightingModel::Phong;    // table
    scene[1].lightingModel = LightingModel::Toon;     // plate
    scene[2].lightingModel = LightingModel::Minnaert; // donut
    scene[3].lightingModel = LightingModel::Phong;    // mug
    scene[4].lightingModel = LightingModel::Minnaert; // coffee
    scene[5].lightingModel = LightingModel::Toon;     // orange
    scene[6].lightingModel = LightingModel::Phong;    // vase

    Light lights[3] = {
        {
            LightType::Point,
            { 0.0f, 3.0f, 2.0f },
            { 0.0f, -1.0f, 0.0f },
            1.0f,
            25.0f,
            8.0f,
            { 0.04f, 0.04f, 0.04f },
            { 1.0f, 1.0f, 1.0f },
            { 0.8f, 0.8f, 0.8f },
            { 1.0f, 0.09f, 0.032f }
        },

        {
            LightType::Directional,
            { 0.0f, 0.0f, 0.0f },
            { 1.0f, -1.0f, 0.0f },
            0.6f,
            25.0f,
            8.0f,
            { 0.03f, 0.03f, 0.03f },
            { 0.8f, 0.85f, 1.0f },
            { 0.5f, 0.5f, 0.6f },
            { 1.0f, 0.0f, 0.0f }
        },

        {
            LightType::Spot,
            { 1.0f, 3.0f, 1.0f },
            { 0.0f, -1.0f, 0.0f },
            1.0f,
            25.0f,
            8.0f,
            { 0.03f, 0.03f, 0.03f },
            { 1.0f, 0.9f, 0.7f },
            { 0.8f, 0.8f, 0.8f },
            { 1.0f, 0.09f, 0.032f }
        }
    };

    int activeLight = 0;

    const float lightSpeed = 0.15f;
    const float intensityStep = 0.1f;
    const float directionStep = 0.05f;
    const float cutoffStep = 2.0f;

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
                    activeLight = 0;
                    break;
                case sf::Keyboard::Key::Num2:
                    activeLight = 1;
                    break;
                case sf::Keyboard::Key::Num3:
                    activeLight = 2;
                    break;
                case sf::Keyboard::Key::A:
                    if (lights[activeLight].type != LightType::Directional)
                        lights[activeLight].position.x -= lightSpeed;
                    break;
                case sf::Keyboard::Key::D:
                    if (lights[activeLight].type != LightType::Directional)
                        lights[activeLight].position.x += lightSpeed;
                    break;
                case sf::Keyboard::Key::Q:
                    if (lights[activeLight].type != LightType::Directional)
                        lights[activeLight].position.y -= lightSpeed;
                    break;
                case sf::Keyboard::Key::E:
                    if (lights[activeLight].type != LightType::Directional)
                        lights[activeLight].position.y += lightSpeed;
                    break;
                case sf::Keyboard::Key::W:
                    if (lights[activeLight].type != LightType::Directional)
                        lights[activeLight].position.z -= lightSpeed;
                    break;
                case sf::Keyboard::Key::S:
                    if (lights[activeLight].type != LightType::Directional)
                        lights[activeLight].position.z += lightSpeed;
                    break;
                case sf::Keyboard::Key::Up:
                    lights[activeLight].intensity += intensityStep;
                    break;
                case sf::Keyboard::Key::Down:
                    lights[activeLight].intensity = std::max(
                        0.0f,
                        lights[activeLight].intensity - intensityStep
                    );
                    break;
                case sf::Keyboard::Key::I:
                    if (lights[activeLight].type == LightType::Spot)
                    {
                        lights[activeLight].direction.y += directionStep;
                        lights[activeLight].direction =
                            normalizeDirection(lights[activeLight].direction);
                    }
                    break;
                case sf::Keyboard::Key::K:
                    if (lights[activeLight].type == LightType::Spot)
                    {
                        lights[activeLight].direction.y -= directionStep;
                        lights[activeLight].direction =
                            normalizeDirection(lights[activeLight].direction);
                    }
                    break;
                case sf::Keyboard::Key::J:
                    if (lights[activeLight].type == LightType::Spot)
                    {
                        lights[activeLight].direction.x -= directionStep;
                        lights[activeLight].direction =
                            normalizeDirection(lights[activeLight].direction);
                    }
                    break;
                case sf::Keyboard::Key::L:
                    if (lights[activeLight].type == LightType::Spot)
                    {
                        lights[activeLight].direction.x += directionStep;
                        lights[activeLight].direction =
                            normalizeDirection(lights[activeLight].direction);
                    }
                    break;
                case sf::Keyboard::Key::U:
                    if (lights[activeLight].type == LightType::Spot)
                        lights[activeLight].cutoff = std::min(
                            90.0f,
                            lights[activeLight].cutoff + cutoffStep
                        );
                    break;
                case sf::Keyboard::Key::O:
                    if (lights[activeLight].type == LightType::Spot)
                        lights[activeLight].cutoff = std::max(
                            1.0f,
                            lights[activeLight].cutoff - cutoffStep
                        );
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
            glUniform1i(
                lightingModelLocation,
                static_cast<GLint>(object.lightingModel)
            );
            glUniform1f(shininessLocation, 32.0f);

            for (int i = 0; i < 3; ++i)
            {
                Light currentLight = lights[i];

                if (i != activeLight)
                    currentLight.intensity = 0.0f;

                uploadLight(currentLight, lightLocations[i]);
            }
            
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
