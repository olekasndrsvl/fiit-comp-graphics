#pragma once
#include <GL/glew.h>
#include "ObjLoader.h"
#include <unordered_map>

struct Part
{
    GLuint vao, vbo;
    GLsizei count;
    GLuint texture, normalMap;
    sf::Vector3f diffuse, emission;
};

using Object = std::vector<Part>;


class GpuAssets
{
public:
    GpuAssets() = default;
    ~GpuAssets();
    GpuAssets(const GpuAssets&) = delete;
    GpuAssets& operator=(const GpuAssets&) = delete;

    GLuint createBuffer();
    Part upload(const Mesh& mesh);
    Object loadObject(const std::string& path, sf::Vector3f offset, float scale,
                      float yaw = 0, bool zUp = false);

private:
    GLuint loadTexture(const std::string& path);
    std::unordered_map<std::string, GLuint> textures;
    std::vector<GLuint> buffers, arrays;
};
