#include <GL/glew.h>
#include <SFML/Window.hpp>
#include <iostream>

int main()
{
    sf::ContextSettings settings;
    settings.depthBits = 24;
    settings.majorVersion = 3;
    settings.minorVersion = 3;
    settings.attributeFlags = sf::ContextSettings::Core;

    sf::Window window(sf::VideoMode({800, 600}), "Lab12", sf::Style::Default,
                      sf::State::Windowed, settings);
    window.setVerticalSyncEnabled(true);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK)
    {
        std::cerr << "Failed to initialize GLEW\n";
        return 1;
    }
    glGetError();
    glViewport(0, 0, 800, 600);
    glEnable(GL_DEPTH_TEST);

    while (window.isOpen())
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();
            if (const auto* resized = event->getIf<sf::Event::Resized>())
                glViewport(0, 0, static_cast<int>(resized->size.x),
                           static_cast<int>(resized->size.y));
        }
        if (!window.isOpen())
            break;

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        // TODO: Add Lab12 rendering here.
        window.display();
    }
}
