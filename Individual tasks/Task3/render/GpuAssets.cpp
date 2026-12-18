#include "GpuAssets.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <cmath>
#include <cstddef>
#include <stdexcept>

GLuint GpuAssets::loadTexture(const std::string& path)
{
    if (auto it = textures.find(path); it != textures.end())
        return it->second;

    GLuint textureID;
    glGenTextures(1, &textureID);
    textures.emplace(path, textureID);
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

Part GpuAssets::upload(const Mesh& mesh)
{
    Part part{};
    const auto& material = mesh.material;
    part.diffuse = material.diffuse;
    part.emission = material.emission;
    if (!material.diffuseMap.empty()) part.texture = loadTexture(material.diffuseMap);
    if (!material.normalMap.empty()) part.normalMap = loadTexture(material.normalMap);

    part.count = static_cast<GLsizei>(mesh.vertices.size());
    glGenVertexArrays(1, &part.vao);
    arrays.push_back(part.vao);
    glBindVertexArray(part.vao);
    part.vbo = createBuffer();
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

Object GpuAssets::loadObject(const std::string& path, sf::Vector3f offset, float scale, float yaw, bool zUp)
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

GLuint GpuAssets::createBuffer()
{
    GLuint id;
    glGenBuffers(1, &id);
    buffers.push_back(id);
    return id;
}

GpuAssets::~GpuAssets()
{
    glDeleteVertexArrays(static_cast<GLsizei>(arrays.size()), arrays.data());
    glDeleteBuffers(static_cast<GLsizei>(buffers.size()), buffers.data());
    for (const auto& [path, texture] : textures)
        glDeleteTextures(1, &texture);
}
