#include <GL/glew.h>
#include <SFML/Window.hpp>
#include "SceneRenderer.h"
#include <random>
#include <cmath>
#include <algorithm>
#include <SFML/System/Clock.hpp>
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
    window.setKeyRepeatEnabled(false);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) return 1;
    while (glGetError() != GL_NO_ERROR) {}
    glEnable(GL_DEPTH_TEST);
    glClearColor(.13f, .21f, .32f, 1);

    GLuint program = buildProgram("shaders/model.vert", "shaders/model.frag");
    glUseProgram(program);
    glActiveTexture(GL_TEXTURE0);
    glUniform1i(glGetUniformLocation(program, "uTexture"), 0);
    glUniform1i(glGetUniformLocation(program, "uNormalMap"), 1);
    const GLint aspectLocation = glGetUniformLocation(program, "aspect");

    const GLint positionLocation = glGetUniformLocation(program, "cameraPosition");
    const GLint targetLocation = glGetUniformLocation(program, "cameraTarget");
    const GLint upLocation = glGetUniformLocation(program, "cameraUp");

    SceneRenderer renderer(program);
    World world(std::random_device{}());
    renderer.setWorld(world);
    Airship ship;
    sf::Clock clock;
    bool aiming = false;
    bool running = true;
    while (running)
    {
        while (auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                running = false;
            if (auto key = event->getIf<sf::Event::KeyPressed>())
            {
                if (key->code == sf::Keyboard::Key::Escape) running = false;
                if (key->code == sf::Keyboard::Key::V) aiming = !aiming;
                if (key->code == sf::Keyboard::Key::R)
                {
                    world.generate(std::random_device{}());
                    renderer.setWorld(world);
                }
            }
        }

        const float dt = std::min(clock.restart().asSeconds(), 0.1f);
        if (window.hasFocus()) ship.update(dt);

        const auto [width, height] = window.getSize();
        if (!width || !height) continue;
        glViewport(0, 0, width, height);
        glUniform1f(aspectLocation, static_cast<float>(width) / height);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        const sf::Vector3f up{0, 1, 0};
        const auto heading = ship.forward();
        const auto camera = aiming ? ship.position - up * 0.65f
                                   : ship.position - heading * 10.f + up * 9.f;
        const auto target = aiming ? camera - up : ship.position + heading * 4.f;
        const auto cameraUp = aiming ? heading : up;
        glUniform3f(positionLocation, camera.x, camera.y, camera.z);
        glUniform3f(targetLocation, target.x, target.y, target.z);
        glUniform3f(upLocation, cameraUp.x, cameraUp.y, cameraUp.z);

        renderer.render(ship.position, ship.yaw);
        checkError();
        window.display();
    }

    glDeleteProgram(program);
}
catch (const std::exception& e)
{
    std::cerr << e.what() << '\n';
    return 1;
}
