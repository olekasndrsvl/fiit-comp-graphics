#include "game/Airship.h"
#include "game/World.h"
#include "render/SceneRenderer.h"
#include <SFML/Window.hpp>
#include <SFML/System/Clock.hpp>
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <random>
#include <string>
#include <stdexcept>

FlightInput readInput()
{
    using Key = sf::Keyboard::Key;
    auto axis = [](Key positive, Key negative) {
        return float(sf::Keyboard::isKeyPressed(positive) - sf::Keyboard::isKeyPressed(negative));
    };
    return {axis(Key::A, Key::D), axis(Key::W, Key::S), axis(Key::E, Key::Q)};
}

int main(int argc, char** argv) try
{
    if (argc > 0)
        std::filesystem::current_path(std::filesystem::absolute(argv[0]).parent_path());
    sf::ContextSettings settings;
    settings.depthBits = 24;
    settings.majorVersion = 3;
    settings.minorVersion = 3;
    sf::Window window(sf::VideoMode({1152, 768}), "Task 3 - Winter | Delivered: 0",
                      sf::Style::Default, sf::State::Windowed, settings);
    window.setVerticalSyncEnabled(true);
    window.setKeyRepeatEnabled(false);
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) throw std::runtime_error("GLEW initialization failed");
    while (glGetError() != GL_NO_ERROR) {}

    SceneRenderer renderer;
    World world(std::random_device{}());
    renderer.setWorld(world);
    Airship ship;
    sf::Clock clock;
    std::size_t displayedCount = 0;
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
                if (key->code == sf::Keyboard::Key::Space)
                    world.dropParcel(ship.position, ship.yaw);
                if (key->code == sf::Keyboard::Key::V) aiming = !aiming;
                if (key->code == sf::Keyboard::Key::R)
                {
                    world.generate(std::random_device{}());
                    renderer.setWorld(world);
                }
            }
        }

        const float dt = std::min(clock.restart().asSeconds(), 0.1f);
        if (window.hasFocus())
            ship.update(readInput(), dt);

        world.updateParcels(dt);
        if (displayedCount != world.gifts().size())
        {
            displayedCount = world.gifts().size();
            window.setTitle("Task 3 | Delivered: " + std::to_string(displayedCount));
        }

        const auto [width, height] = window.getSize();
        if (!width || !height)
            continue;
        renderer.render(world, ship, ship.camera(aiming), width, height);
        window.display();
    }

}
catch (const std::exception& e)
{
    std::cerr << e.what() << '\n';
    return 1;
}
