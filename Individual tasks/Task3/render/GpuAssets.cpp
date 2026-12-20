#include "GpuAssets.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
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
    if (!material.diffuseMap.empty())
        part.texture = loadTexture(material.diffuseMap);
    if (!material.normalMap.empty())
        part.normalMap = loadTexture(material.normalMap);

    part.count = static_cast<GLsizei>(mesh.vertices.size());
    glGenVertexArrays(1, &part.vao);
    arrays.push_back(part.vao);
    glBindVertexArray(part.vao);
    part.vbo = createBuffer();
    glBindBuffer(GL_ARRAY_BUFFER, part.vbo);
    glBufferData(GL_ARRAY_BUFFER, mesh.vertices.size() * sizeof(Vertex),
                 mesh.vertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, position)));
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, uv)));
    glEnableVertexAttribArray(1);

    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<void*>(offsetof(Vertex, normal)));
    glEnableVertexAttribArray(2);

    return part;
}

Object GpuAssets::loadObject(const std::string& path)
{
    auto model = loadObj("assets/" + path);
    Object object;
    for (const auto& mesh : model.meshes)
        object.push_back(upload(mesh));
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
