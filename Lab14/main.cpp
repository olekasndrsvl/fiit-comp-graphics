#include <GL/glew.h>
#include <SFML/Window.hpp>
#include <iostream>

const char* vertexSource = R"(
    #version 330 core
    in vec2 coord;

    void main()
    {
        gl_Position = vec4(coord[0] / 2 + 0.5, coord[1]/2 + 0.5,  0.0, 1.0);
    }
)";

const char* fragmentSource = R"(
    #version 330 core
    out vec4 color;

    void main()
    {
        color = vec4(0.0, 1.0, 0.0, 1.0);
    }
)";


void checkError()
{
    if (GLenum error = glGetError())
    {
        std::cerr << "OpenGL error: " << error << '\n';
        std::exit(1);
    }
}


GLuint createShader(GLenum type, const char* source)
{
    GLuint shader = glCreateShader(type);
    checkError();

    glShaderSource(shader, 1, &source, nullptr);
    checkError();

    glCompileShader(shader);
    checkError();

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    checkError();

    if (!success)
    {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::cerr << log << '\n';
        std::exit(1);
    }

    return shader;
}

int main()
{
    sf::ContextSettings settings;
    settings.majorVersion = 3;
    settings.minorVersion = 3;

    sf::Window window(
        sf::VideoMode({600, 600}),
        "Green triangle",
        sf::Style::Default,
        sf::State::Windowed,
        settings
    );

    glewExperimental = GL_TRUE;

    if (glewInit() != GLEW_OK)
        return 1;

    while (glGetError() != GL_NO_ERROR) {}


    GLuint vertex = createShader(GL_VERTEX_SHADER, vertexSource);
    GLuint fragment = createShader(GL_FRAGMENT_SHADER, fragmentSource);


    GLuint program = glCreateProgram();
    checkError();

    glAttachShader(program, vertex);
    checkError();

    glAttachShader(program, fragment);
    checkError();

    glLinkProgram(program);
    checkError();

    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    checkError();

    if (!success)
    {
        char log[1024];
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        std::cerr << log << '\n';
        return 1;
    }

    glDeleteShader(vertex);
    checkError();

    glDeleteShader(fragment);
    checkError();

    GLint coord = glGetAttribLocation(program, "coord");
    checkError();

    if (coord == -1)
        return 1;


    float triangle[] = {
        -1.0f, -1.0f,
         0.0f,  1.0f,
         1.0f, -1.0f
    };

    GLuint vbo;

    glGenBuffers(1, &vbo);
    checkError();

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    checkError();

    glBufferData(GL_ARRAY_BUFFER, sizeof(triangle),
                 triangle, GL_STATIC_DRAW);
    checkError();

    glEnableVertexAttribArray(coord);
    checkError();

    glVertexAttribPointer(coord, 2, GL_FLOAT,
                          GL_FALSE, 0, nullptr);
    checkError();

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    checkError();

    glClearColor(0, 0, 0, 1);
    checkError();

    glUseProgram(program);
    checkError();

    while (window.isOpen())
    {
        while (const auto event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                window.close();
        }

        if (!window.isOpen())
            break;

        glClear(GL_COLOR_BUFFER_BIT);
        checkError();

        glDrawArrays(GL_TRIANGLES, 0, 3);
        checkError();

        window.display();
    }

    glDeleteBuffers(1, &vbo);
    glDeleteProgram(program);

    return 0;
}