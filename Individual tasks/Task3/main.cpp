#include <GL/glew.h>
#include <SFML/Window.hpp>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <cmath>
#include <algorithm>
#include <numbers>
#include <SFML/System/Clock.hpp>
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
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &nrChannels, 4);
    if (data)
    {
        constexpr GLenum format = GL_RGBA;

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


struct Part
{
    GLuint vao, vbo;
    GLsizei count;
    GLuint texture, normalMap;
    sf::Vector3f diffuse, emission;
};

using Object = std::vector<Part>;

Part upload(const Mesh& mesh)
{
    Part part{};
    const auto& material = mesh.material;
    part.diffuse = material.diffuse;
    part.emission = material.emission;
    if (!material.diffuseMap.empty()) part.texture = loadTexture(material.diffuseMap);
    if (!material.normalMap.empty()) part.normalMap = loadTexture(material.normalMap);

    part.count = static_cast<GLsizei>(mesh.vertices.size());
    glGenVertexArrays(1, &part.vao);
    glBindVertexArray(part.vao);
    glGenBuffers(1, &part.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, part.vbo);
    glBufferData(GL_ARRAY_BUFFER, mesh.vertices.size() * sizeof(Vertex),
                 mesh.vertices.data(), GL_STATIC_DRAW);
    auto attribute = [](GLuint id, int count, size_t offset) {
        glVertexAttribPointer(id, count, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                              reinterpret_cast<void*>(offset));
        glEnableVertexAttribArray(id);
    };
    attribute(0, 3, offsetof(Vertex, position));
    attribute(1, 2, offsetof(Vertex, uv));
    attribute(2, 3, offsetof(Vertex, normal));
    return part;
}

Object loadObject(const std::string& path, sf::Vector3f offset, float scale,
                  float yaw = 0, bool zUp = false)
{
    auto model = loadObj("assets/" + path);
    Object object;
    const float c = std::cos(yaw), s = std::sin(yaw);
    auto rotate = [=](sf::Vector3f v) {
        if (zUp) v = {v.x, v.z, -v.y};
        return sf::Vector3f{c*v.x + s*v.z, v.y, -s*v.x + c*v.z};
    };
    for (auto& mesh : model.meshes)
    {
        for (auto& v : mesh.vertices)
        {
            v.position = offset + rotate(v.position) * scale;
            v.normal = rotate(v.normal);
        }
        object.push_back(upload(mesh));
    }
    return object;
}

void draw(GLuint program, const Part& part)
{
    glBindVertexArray(part.vao);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, part.texture);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, part.normalMap);
    glUniform1i(glGetUniformLocation(program, "hasTexture"), part.texture != 0);
    glUniform1i(glGetUniformLocation(program, "hasNormalMap"), part.normalMap != 0);
    glUniform3f(glGetUniformLocation(program, "diffuse"), part.diffuse.x, part.diffuse.y, part.diffuse.z);
    glUniform3f(glGetUniformLocation(program, "emission"), part.emission.x, part.emission.y, part.emission.z);
    glDrawArrays(GL_TRIANGLES, 0, part.count);
}

struct Airship
{
    sf::Vector3f position{0, 5, 10};
    float yaw = 0;

    sf::Vector3f forward() const
    {
        return {-std::sin(yaw), 0, -std::cos(yaw)};
    }

    void update(float dt)
    {
        using Key = sf::Keyboard::Key;
        auto pressed = [](Key key) { return sf::Keyboard::isKeyPressed(key); };
        yaw += (pressed(Key::A) - pressed(Key::D)) * 1.5f * dt;
        position += forward() * ((pressed(Key::W) - pressed(Key::S)) * 6.f * dt);
        position.y += (pressed(Key::E) - pressed(Key::Q)) * 3.f * dt;
        position.y = std::clamp(position.y, 0.7f, 35.f);
    }
};

Object makeGround()
{
    Mesh mesh;
    mesh.material.diffuseMap = "assets/snow.png";
    auto corner = [](float x, float z) {
        return Vertex{{x, -0.02f, z}, {x / 10.f, z / 10.f}, {0, 1, 0}};
    };
    const auto a = corner(-500, -500), b = corner(-500, 500);
    const auto c = corner(500, 500), d = corner(500, -500);
    mesh.vertices = {a, b, c, a, c, d};
    return {upload(mesh)};
}

int main(int argc, char** argv) try
{
    if (argc > 0) std::filesystem::current_path(std::filesystem::absolute(argv[0]).parent_path());
    sf::ContextSettings settings;
    settings.depthBits = 24;
    settings.majorVersion = 3;
    settings.minorVersion = 3;
    sf::Window window(sf::VideoMode({1152, 768}), "Task 3 - Winter",
                      sf::Style::Default, sf::State::Windowed, settings);
    window.setVerticalSyncEnabled(true);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) return 1;
    while (glGetError() != GL_NO_ERROR) {}
    glEnable(GL_DEPTH_TEST);
    glClearColor(.13f, .21f, .32f, 1);

    GLuint program = buildProgram("assets/model.vert", "assets/model.frag");
    glUseProgram(program);
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(glGetUniformLocation(program, "uTexture"), 0);
    glUniform1i(glGetUniformLocation(program, "uNormalMap"), 1);
    const GLint aspectLocation = glGetUniformLocation(program, "aspect");

    const GLint offsetLocation = glGetUniformLocation(program, "offset");
    const GLint yawLocation = glGetUniformLocation(program, "yaw");
    const GLint viewLocation = glGetUniformLocation(program, "view");

    const Object ground = makeGround();
    const Object airship = loadObject("vintage_airship/vintage_airship.obj", {}, 0.154f,
                                       std::numbers::pi_v<float>);
    const Object scene[] = {
        loadObject("gift/gift.obj", {-0.75f, 0.55f, 1.65f}, 0.5f, -0.4f),
        loadObject("snowy_wooden_hut/snowy_wooden_hut.obj", {2.35f, 0.1f, 0}, 0.53f, -0.45f),
        loadObject("christmas-tree-3d-scan/Christmas Tree Color mm.obj",
                   {-3.25f, 0, 0.8f}, 0.00255f, 0, true)
    };

    Airship ship;
    sf::Clock clock;
    bool running = true;
    while (running)
    {
        while (auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                running = false;
            if (auto key = event->getIf<sf::Event::KeyPressed>())
                if (key->code == sf::Keyboard::Key::Escape)
                    running = false;
        }

        const float dt = std::min(clock.restart().asSeconds(), 0.1f);
        if (window.hasFocus()) ship.update(dt);

        const auto [width, height] = window.getSize();
        if (!width || !height) continue;
        glViewport(0, 0, width, height);
        glUniform1f(aspectLocation, static_cast<float>(width) / height);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const sf::Vector3f up{0, 1, 0};
        const auto camera = ship.position - ship.forward() * 10.f + up * 9.f;
        const auto target = ship.position + ship.forward() * 4.f;
        const auto forward = (target - camera).normalized();
        const auto right = forward.cross(up).normalized();
        const auto cameraUp = right.cross(forward);
        const float view[] = {
            right.x, cameraUp.x, -forward.x, 0,
            right.y, cameraUp.y, -forward.y, 0,
            right.z, cameraUp.z, -forward.z, 0,
            -right.dot(camera), -cameraUp.dot(camera), forward.dot(camera), 1
        };
        glUniformMatrix4fv(viewLocation, 1, GL_FALSE, view);

        glUniform3f(offsetLocation, 0, 0, 0);
        glUniform1f(yawLocation, 0);
        draw(program, ground.front());
        for (const auto& object : scene)
            for (const auto& part : object)
                draw(program, part);

        glUniform3f(offsetLocation, ship.position.x, ship.position.y, ship.position.z);
        glUniform1f(yawLocation, ship.yaw);
        for (const auto& part : airship)
            draw(program, part);
        checkError();
        window.display();
    }

    auto release = [](const Object& object) {
        for (const auto& part : object)
        {
            glDeleteBuffers(1, &part.vbo);
            glDeleteVertexArrays(1, &part.vao);
            glDeleteTextures(1, &part.texture);
            glDeleteTextures(1, &part.normalMap);
        }
    };
    release(ground);
    release(airship);
    for (const auto& object : scene) release(object);
    glDeleteProgram(program);
}
catch (const std::exception& e)
{
    std::cerr << e.what() << '\n';
    return 1;
}
