#include <GL/glew.h>
#include <SFML/Window.hpp>

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <numbers>
#include <string>
#include <vector>

struct Vertex
{
    float x; float y;
    float r; float g; float b;
};

struct RGB { float r, g, b; };

RGB hue(float h)
{
    h = h - std::floor(h);
    const float r = std::fabs(h * 6.0F - 3.0F) - 1.0F;
    const float g = 2.0F - std::fabs(h * 6.0F - 2.0F);
    const float b = 2.0F - std::fabs(h * 6.0F - 4.0F);
    return {
        std::clamp(r, 0.0F, 1.0F),
        std::clamp(g, 0.0F, 1.0F),
        std::clamp(b, 0.0F, 1.0F)
    };
}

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

std::vector<Vertex> createVertices(Figure figure)
{
    if (figure == Figure::Quadrilateral)
    {
        return {
            {-0.7F, -0.55F, 1.0F, 0.0F, 0.0F},
            { 0.7F, -0.55F, 0.0F, 1.0F, 0.0F},
            {-0.7F,  0.55F, 0.0F, 0.0F, 1.0F},
            { 0.7F,  0.55F, 1.0F, 1.0F, 0.0F}
        };
    }

    if (figure == Figure::Fan)
    {
        std::vector<Vertex> v;
        v.push_back({0.0F, -0.65F, 1.0F, 1.0F, 1.0F});

        const float pts[5][2] = {
            {-0.8F, -0.2F},
            {-0.5F,  0.35F},
            { 0.0F,  0.7F},
            { 0.5F,  0.35F},
            { 0.8F, -0.2F}
        };

        for (int i = 0; i < 5; ++i)
        {
            const RGB c = hue(static_cast<float>(i) / 5.0F);
            v.push_back({pts[i][0], pts[i][1], c.r, c.g, c.b});
        }
        return v;
    }

    std::vector<Vertex> v;
    v.push_back({0.0F, 0.0F, 1.0F, 1.0F, 1.0F});

    for (int i = 0; i <= 5; ++i)
    {
        const float t = static_cast<float>(i % 5) / 5.0F;
        const float angle = std::numbers::pi_v<float> / 2.0F
                          + 2.0F * std::numbers::pi_v<float> * i / 5.0F;
        const RGB c = hue(t);
        v.push_back({
            0.7F * std::cos(angle),
            0.7F * std::sin(angle),
            c.r, c.g, c.b
        });
    }
    return v;
}

GLenum primitiveFor(Figure figure)
{
    return figure == Figure::Quadrilateral ? GL_TRIANGLE_STRIP
                                            : GL_TRIANGLE_FAN;
}

const char* figureName(Figure figure)
{
    return figure == Figure::Quadrilateral ? "Quadrilateral"
         : figure == Figure::Fan           ? "Fan"
                                            : "Pentagon";
}

void updateTitle(sf::Window& window, Figure figure)
{
    window.setTitle(std::string("Lab 11 - Gradient - ") + figureName(figure));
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

    while (glGetError() != GL_NO_ERROR) {}

    GLint nrAttributes = 0;
    glGetIntegerv(GL_MAX_VERTEX_ATTRIBS, &nrAttributes);
    std::cout << "Maximum vertex attributes: " << nrAttributes << std::endl;

    const GLuint program = buildProgram("shaders/gradient.vert",
                                        "shaders/gradient.frag");

    GLuint vbo = 0;
    glGenBuffers(1, &vbo);
    checkError();
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    checkError();

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE,
                          sizeof(Vertex), (void*)offsetof(Vertex, x));
    checkError();

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
                          sizeof(Vertex), (void*)offsetof(Vertex, r));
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

                if      (key->code == sf::Keyboard::Key::Num1) { figure = Figure::Quadrilateral; figureChanged = true; }
                else if (key->code == sf::Keyboard::Key::Num2) { figure = Figure::Fan;           figureChanged = true; }
                else if (key->code == sf::Keyboard::Key::Num3) { figure = Figure::Pentagon;      figureChanged = true; }
                else if (key->code == sf::Keyboard::Key::Escape) running = false;

                if (figureChanged)
                {
                    uploadFigure();
                    updateTitle(window, figure);
                }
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

    glDeleteProgram(program);
    checkError();

    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
    glDeleteBuffers(1, &vbo);
    checkError();

    window.close();
    return 0;
}