#include "ShaderProgram.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace
{
GLuint compile(GLenum type, const char* path)
{
    std::ifstream file(path);
    if (!file) throw std::runtime_error(std::string("Cannot open ") + path);
    std::ostringstream stream;
    stream << file.rdbuf();
    const auto source = stream.str();
    const char* text = source.c_str();
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        char log[2048]{};
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        glDeleteShader(shader);
        throw std::runtime_error(std::string(path) + ": " + log);
    }
    return shader;
}
}

ShaderProgram::ShaderProgram(const char* vertexPath, const char* fragmentPath)
    : id(glCreateProgram())
{
    try
    {
        auto attach = [&](GLenum type, const char* path) {
            GLuint shader = compile(type, path);
            glAttachShader(id, shader);
            glDeleteShader(shader); // OpenGL keeps attached shaders alive.
        };
        attach(GL_VERTEX_SHADER, vertexPath);
        attach(GL_FRAGMENT_SHADER, fragmentPath);
        glLinkProgram(id);
        GLint success;
        glGetProgramiv(id, GL_LINK_STATUS, &success);
        if (!success)
        {
            char log[2048]{};
            glGetProgramInfoLog(id, sizeof(log), nullptr, log);
            throw std::runtime_error(std::string("Shader link failed: ") + log);
        }
    }
    catch (...)
    {
        glDeleteProgram(id);
        throw;
    }
}

GLint ShaderProgram::location(const char* name) const
{
    const GLint result = glGetUniformLocation(id, name);
    if (result < 0) throw std::runtime_error(std::string("Missing uniform: ") + name);
    return result;
}

ShaderProgram::~ShaderProgram()
{
    glDeleteProgram(id);
}
