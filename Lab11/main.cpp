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

enum class Figure
{
    Quadrilateral,
    Fan,
    Pentagon
};

enum class RenderMode
{
    Constant,
    Uniform,
    Gradient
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

GLuint getProgram(
    RenderMode mode,
    GLuint constantProgram,
    GLuint uniformProgram,
    GLuint gradientProgram
)
{
    switch (mode)
    {
    case RenderMode::Constant:
        return constantProgram;

    case RenderMode::Uniform:
        return uniformProgram;

    case RenderMode::Gradient:
        return gradientProgram;
    }

    return gradientProgram;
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

        const float colors[5][3] = {
            {1.0F, 0.0F, 0.0F},
            {1.0F, 1.0F, 0.0F},
            {0.0F, 1.0F, 0.0F},
            {0.0F, 1.0F, 1.0F},
            {0.0F, 0.0F, 1.0F}
        };

        for (int i = 0; i < 5; ++i)
        {
            v.push_back({
                pts[i][0],
                pts[i][1],
                colors[i][0],
                colors[i][1],
                colors[i][2]
                });
        }
        return v;
    }

    std::vector<Vertex> v;
    v.push_back({0.0F, 0.0F, 1.0F, 1.0F, 1.0F});

    const float colors[5][3] = {
        {1.0F, 0.0F, 0.0F},
        {1.0F, 1.0F, 0.0F},
        {0.0F, 1.0F, 0.0F},
        {0.0F, 1.0F, 1.0F},
        {0.0F, 0.0F, 1.0F}
    };

    for (int i = 0; i <= 5; ++i)
    {
        const float angle =
            std::numbers::pi_v<float> / 2.0F
            + 2.0F * std::numbers::pi_v<float> *i / 5.0F;

        const auto& c = colors[i % 5];

        v.push_back({
            0.7F * std::cos(angle),
            0.7F * std::sin(angle),
            c[0], c[1], c[2]
            });
    }
    return v;
}

GLenum primitiveFor(Figure figure)
{
    return figure == Figure::Quadrilateral
        ? GL_TRIANGLE_STRIP
        : GL_TRIANGLE_FAN;
}

const char* figureName(Figure figure)
{
    return figure == Figure::Quadrilateral ? "Quadrilateral"
        : figure == Figure::Fan ? "Fan"
        : "Pentagon";
}

const char* modeName(RenderMode mode)
{
    switch (mode)
    {
    case RenderMode::Constant:
        return "Constant";

    case RenderMode::Uniform:
        return "Uniform";

    case RenderMode::Gradient:
        return "Gradient";
    }

    return "Unknown";
}

void updateTitle(
    sf::Window& window,
    Figure figure,
    RenderMode mode
)
{
    window.setTitle(
        std::string("Lab 11 - ")
        + figureName(figure)
        + " - "
        + modeName(mode)
    );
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
    checkError();

    std::cout << "Maximum vertex attributes: "
        << nrAttributes << std::endl;

    if (nrAttributes < 2)
    {
        std::cerr << "Not enough vertex attributes\n";
        return 1;
    }

    const GLuint constantProgram = buildProgram(
        "shaders/flat.vert",
        "shaders/constant.frag"
    );

    const GLuint uniformProgram = buildProgram(
        "shaders/flat.vert",
        "shaders/uniform.frag"
    );

    const GLuint gradientProgram = buildProgram(
        "shaders/gradient.vert",
        "shaders/gradient.frag"
    );

    const GLint colorLocation =
        glGetUniformLocation(uniformProgram, "uColor");

    if (colorLocation == -1)
    {
        std::cerr << "Uniform uColor not found\n";
        return 1;
    }

    GLuint vao = 0;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);
    checkError();

    GLuint vbo = 0;
    glGenBuffers(1, &vbo);
    checkError();
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    checkError();

    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        0,
        2,
        GL_FLOAT,
        GL_FALSE,
        sizeof(Vertex),
        (void*)offsetof(Vertex, x)
    );
    checkError();

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 
                          sizeof(Vertex), (void*)offsetof(Vertex, r));
    checkError();

    Figure figure = Figure::Quadrilateral;
    RenderMode mode = RenderMode::Constant;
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
    updateTitle(window, figure, mode);

    glClearColor(0.0F, 0.0F, 0.0F, 1.0F);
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
                bool modeChanged = false;

                if (key->code == sf::Keyboard::Key::Num1)
                {
                    figure = Figure::Quadrilateral;
                    figureChanged = true;
                }
                else if (key->code == sf::Keyboard::Key::Num2)
                {
                    figure = Figure::Fan;
                    figureChanged = true;
                }
                else if (key->code == sf::Keyboard::Key::Num3)
                {
                    figure = Figure::Pentagon;
                    figureChanged = true;
                }
                else if (key->code == sf::Keyboard::Key::Num4)
                {
                    mode = RenderMode::Constant;
                    modeChanged = true;
                }
                else if (key->code == sf::Keyboard::Key::Num5)
                {
                    mode = RenderMode::Uniform;
                    modeChanged = true;
                }
                else if (key->code == sf::Keyboard::Key::Num6)
                {
                    mode = RenderMode::Gradient;
                    modeChanged = true;
                }
                else if (key->code == sf::Keyboard::Key::Escape)
                {
                    running = false;
                }

                if (figureChanged)
                    uploadFigure();

                if (figureChanged || modeChanged)
                    updateTitle(window, figure, mode);
            }
        }

        if (!running)
            break;

        glClear(GL_COLOR_BUFFER_BIT);
        checkError();

        const GLuint currentProgram = getProgram(
            mode,
            constantProgram,
            uniformProgram,
            gradientProgram
        );

        glUseProgram(currentProgram);
        checkError();

        if (mode == RenderMode::Uniform)
        {
            glUniform3f(colorLocation, 0.0f, 0.5f, 0.0f);
            checkError();
        }

        glBindVertexArray(vao);
        checkError();

        glDrawArrays(
            primitiveFor(figure),
            0,
            vertexCount
        );
        checkError();

        window.display();
    }

    glUseProgram(0);
    glBindVertexArray(0);

    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);

    glDeleteProgram(constantProgram);
    glDeleteProgram(uniformProgram);
    glDeleteProgram(gradientProgram);

    checkError();

    window.close();

    return 0;
}
