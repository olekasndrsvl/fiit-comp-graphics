#include <GL/glew.h>
#include <SFML/Window.hpp>

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <numbers>
#include <string>
#include <vector>

const char* vertexSource = R"(
    #version 330 core
    in vec2 coord;

    void main()
    {
        gl_Position = vec4(coord, 0.0, 1.0);
    }
)";

const char* fragmentSource = R"(
    #version 330 core
    out vec4 color;

    void main()
    {
        color = vec4(0.1, 0.8, 0.3, 1.0);
    }
)";

struct Vertex
{
    float x;
    float y;
};

enum class Figure
{
    Quadrilateral,
    Fan,
    Pentagon
};

void checkError()
{
    if (const GLenum error = glGetError())
    {
        std::cerr << "OpenGL error: " << error << '\n';
        std::exit(1);
    }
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

std::vector<Vertex> createVertices(Figure figure)
{
    if (figure == Figure::Quadrilateral)
    {
        return {
            {-0.7F, -0.55F},
            { 0.7F, -0.55F},
            {-0.7F,  0.55F},
            { 0.7F,  0.55F}
        };
    }

    if (figure == Figure::Fan)
    {
        return {
            { 0.0F, -0.65F},
            {-0.8F, -0.2F},
            {-0.5F,  0.35F},
            { 0.0F,  0.7F},
            { 0.5F,  0.35F},
            { 0.8F, -0.2F}
        };
    }

    std::vector<Vertex> vertices{{0, 0}};
    for (int i = 0; i <= 5; ++i)
    {
        const float angle = std::numbers::pi_v<float> / 2.0F
                          + 2.0F * std::numbers::pi_v<float> * i / 5.0F;

        vertices.push_back({
            0.7F * std::cos(angle),
            0.7F * std::sin(angle)
        });
    }

    return vertices;
}

GLenum primitiveFor(Figure figure)
{
    return figure == Figure::Quadrilateral ? GL_TRIANGLE_STRIP
                                            : GL_TRIANGLE_FAN;
}

void updateTitle(sf::Window& window, Figure figure)
{
    const char* figureName = figure == Figure::Quadrilateral ? "Quadrilateral"
                           : figure == Figure::Fan           ? "Fan"
                                                              : "Pentagon";

    window.setTitle(std::string("Lab 11 - ") + figureName);
}

int main()
{
    sf::ContextSettings settings;
    settings.majorVersion = 3;
    settings.minorVersion = 3;

    sf::Window window(
        sf::VideoMode({700, 700}),
        "Lab 11",
        sf::Style::Default,
        sf::State::Windowed,
        settings
    );
    window.setVerticalSyncEnabled(true);

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK)
        return 1;

    while (glGetError() != GL_NO_ERROR)
    {
    }

    const GLuint vertexShader = createShader(GL_VERTEX_SHADER, vertexSource);
    const GLuint fragmentShader = createShader(GL_FRAGMENT_SHADER, fragmentSource);

    const GLuint program = glCreateProgram();
    checkError();

    glAttachShader(program, vertexShader);
    checkError();
    glAttachShader(program, fragmentShader);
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
        return 1;
    }

    glDeleteShader(vertexShader);
    checkError();
    glDeleteShader(fragmentShader);
    checkError();

    const GLint coord = glGetAttribLocation(program, "coord");
    checkError();

    if (coord == -1)
        return 1;

    GLuint vbo = 0;
    glGenBuffers(1, &vbo);
    checkError();
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    checkError();

    glEnableVertexAttribArray(static_cast<GLuint>(coord));
    checkError();
    glVertexAttribPointer(static_cast<GLuint>(coord), 2, GL_FLOAT, GL_FALSE,
                          sizeof(Vertex), nullptr);
    checkError();

    Figure figure = Figure::Quadrilateral;
    GLsizei vertexCount = 0;

    const auto uploadFigure = [&]
    {
        const std::vector<Vertex> vertices = createVertices(figure);
        vertexCount = static_cast<GLsizei>(vertices.size());

        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        checkError();
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                     vertices.data(), GL_STATIC_DRAW);
        checkError();
        glBindBuffer(GL_ARRAY_BUFFER, 0);
        checkError();
    };

    uploadFigure();
    updateTitle(window, figure);

    glClearColor(0, 0, 0, 1);
    checkError();
    glUseProgram(program);
    checkError();

    bool running = true;
    while (running)
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                running = false;

            if (const auto* resized = event->getIf<sf::Event::Resized>())
            {
                glViewport(0, 0, resized->size.x, resized->size.y);
                checkError();
            }

            if (const auto* key = event->getIf<sf::Event::KeyPressed>())
            {
                bool figureChanged = false;

                if (key->code == sf::Keyboard::Key::Num1)
                    figure = Figure::Quadrilateral, figureChanged = true;
                else if (key->code == sf::Keyboard::Key::Num2)
                    figure = Figure::Fan, figureChanged = true;
                else if (key->code == sf::Keyboard::Key::Num3)
                    figure = Figure::Pentagon, figureChanged = true;
                else if (key->code == sf::Keyboard::Key::Escape)
                    running = false;

                if (figureChanged)
                    uploadFigure();

                updateTitle(window, figure);
            }
        }

        if (!running)
            break;

        glClear(GL_COLOR_BUFFER_BIT);
        checkError();
        glDrawArrays(primitiveFor(figure), 0, vertexCount);
        checkError();

        window.display();
    }

    glDisableVertexAttribArray(static_cast<GLuint>(coord));
    checkError();
    glDeleteBuffers(1, &vbo);
    checkError();
    glDeleteProgram(program);
    checkError();

    window.close();
    return 0;
}
