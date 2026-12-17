#include <SFML/System/Time.hpp>
#include "SceneRenderer.h"
#include "ObjLoader.h"
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include <cmath>
#include <array>
#include <cstddef>
#include <numbers>
#include <stdexcept>

GLuint SceneRenderer::loadTexture(const std::string& path)
{
    if (auto it = textures.find(path); it != textures.end())
        return it->second;

    GLuint textureID;
    glGenTextures(1, &textureID);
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
    textures.emplace(path, textureID);
    return textureID;
}

Part SceneRenderer::upload(const Mesh& mesh)
{
    Part part{};
    const auto& material = mesh.material;
    part.diffuse = material.diffuse;
    part.emission = material.emission;
    if (!material.diffuseMap.empty()) part.texture = loadTexture(material.diffuseMap);
    if (!material.normalMap.empty()) part.normalMap = loadTexture(material.normalMap);

    part.count = static_cast<GLsizei>(mesh.vertices.size());
    glGenVertexArrays(1, &part.vao);
    glBindVertexArray(part.vao);
    glGenBuffers(1, &part.vbo);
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

Object SceneRenderer::loadObject(const std::string& path, sf::Vector3f offset, float scale, float yaw, bool zUp)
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

static void bindPart(GLuint program, const Part& part)
{
    glBindVertexArray(part.vao);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, part.texture);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, part.normalMap);
    glUniform1i(glGetUniformLocation(program, "hasTexture"), part.texture != 0);
    glUniform1i(glGetUniformLocation(program, "hasNormalMap"), part.normalMap != 0);
    glUniform3f(glGetUniformLocation(program, "diffuse"), part.diffuse.x, part.diffuse.y, part.diffuse.z);
    glUniform3f(glGetUniformLocation(program, "emission"), part.emission.x, part.emission.y, part.emission.z);
}

Object SceneRenderer::makeGround()
{
    Mesh mesh;
    mesh.material.diffuseMap = "assets/snow.png";
    auto corner = [](float x, float z) {
        return Vertex{{x, -0.02f, z}, {x / 10.f, z / 10.f}, {0, 1, 0}};
    };
    const auto a = corner(-500, -500), b = corner(-500, 500);
    const auto c = corner(500, 500), d = corner(500, -500);
    mesh.vertices = {a, b, c, a, c, d};
    return {upload(mesh)};
}

namespace
{
constexpr float caneScale = 3.2f;
const sf::Vector3f lampBase{1.05f, 0.f, 2.55f};
const sf::Vector3f bulbCenter = lampBase + sf::Vector3f{-0.10f, 0.46f, 0.f} * caneScale;

Mesh makeBulb()
{
    Mesh mesh;
    mesh.material.diffuse = {};
    mesh.material.emission = {1.f, 0.88f, 0.48f};
    constexpr int slices = 16, stacks = 10;
    auto vertex = [](int i, int j) {
        constexpr float pi = std::numbers::pi_v<float>;
        float a = 2 * pi * i / slices;
        float b = pi * (float(j) / stacks - 0.5f);
        sf::Vector3f n{std::cos(a)*std::cos(b), std::sin(b), std::sin(a)*std::cos(b)};
        return Vertex{bulbCenter + n * 0.23f, {}, n};
    };
    for (int i = 0; i < slices; ++i)
        for (int j = 0; j < stacks; ++j)
        {
            auto a = vertex(i, j), b = vertex(i, j+1);
            auto c = vertex(i+1, j+1), d = vertex(i+1, j);
            if (j < stacks-1) mesh.vertices.insert(mesh.vertices.end(), {a,b,c});
            if (j > 0) mesh.vertices.insert(mesh.vertices.end(), {a,c,d});
        }
    return mesh;
}
}

namespace
{
struct Instance
{
    sf::Vector3f offset;
    float yaw;
};

void attachInstances(const Object& model, GLuint vbo)
{
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    for (const auto& part : model)
    {
        glBindVertexArray(part.vao);
        glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(Instance),
                              reinterpret_cast<void*>(offsetof(Instance, offset)));
        glVertexAttribPointer(4, 1, GL_FLOAT, GL_FALSE, sizeof(Instance),
                              reinterpret_cast<void*>(offsetof(Instance, yaw)));
        for (GLuint id : {3u, 4u})
        {
            glEnableVertexAttribArray(id);
            glVertexAttribDivisor(id, 1);
        }
    }
}
}

SceneRenderer::SceneRenderer(GLuint program)
    : program(program),
      instancedLocation(glGetUniformLocation(program, "instanced")),
      offsetLocation(glGetUniformLocation(program, "offset")),
      yawLocation(glGetUniformLocation(program, "yaw")),
      lightsLocation(glGetUniformLocation(program, "lampPositions[0]")),
      timeLocation(glGetUniformLocation(program, "windTime")),
      treeHeightLocation(glGetUniformLocation(program, "treeHeight"))
{
    ground = makeGround();
    airship = loadObject("vintage_airship/vintage_airship.obj", {}, 0.154f, std::numbers::pi_v<float>);
    tree = loadObject("christmas-tree-3d-scan/Christmas Tree Color mm.obj",
                      {-0.21f, 0, 0.90f}, 0.00255f, 0, true);
    gift = loadObject("gift/gift.obj", {-1.3f, 0.55f, 1.95f}, 0.5f, -0.4f);
    house = loadObject("snowy_wooden_hut/snowy_wooden_hut.obj", {0, 0.08f, 0}, 0.53f);
    using enum DecorationType;
    auto add = [&](DecorationType type, const std::string& name, float scale) {
        decorations.emplace(type, loadObject("decorations/pack/" + name + ".obj", {}, scale));
    };
    add(Snowman, "Character_Snowman", 1.2f);
    add(Reindeer, "Character_Reindeer", 1.2f);
    add(Elf, "Character_Elf", 1.4f);
    add(Gingerbread, "Character_Gingerbread", 1.3f);
    add(Santa, "Character_Santa", 1.2f);
    add(Tree, "Environment_ChristmasTree", 0.85f);
    lamp = loadObject("decorations/pack/Prop_CandyCane.obj", lampBase, caneScale);
    lamp.push_back(upload(makeBulb()));
    add(Sleigh, "Vehicle_SantaSleigh", 1.f);
    decorations.emplace(Carousel, loadObject("decorations/carousel/carousel.obj", {}, 0.65f));

    glGenBuffers(1, &buildings.vbo);
    attachInstances(house, buildings.vbo);
    attachInstances(lamp, buildings.vbo);
    for (const auto& [type, model] : decorations)
    {
        auto& group = groups[type];
        glGenBuffers(1, &group.vbo);
        attachInstances(model, group.vbo);
    }
}

void SceneRenderer::drawObject(const Object& model, sf::Vector3f position, float yaw, float treeHeight) const
{
    glUniform3f(offsetLocation, position.x, position.y, position.z);
    glUniform1f(yawLocation, yaw);
    glUniform1f(treeHeightLocation, treeHeight);
    for (const auto& part : model)
    {
        bindPart(program, part);
        glDrawArrays(GL_TRIANGLES, 0, part.count);
    }
}

void SceneRenderer::drawInstances(const Object& model, const Instances& instances, float treeHeight) const
{
    if (!instances.count) return;
    glUniform1f(treeHeightLocation, treeHeight);
    for (const auto& part : model)
    {
        bindPart(program, part);
        glDrawArraysInstanced(GL_TRIANGLES, 0, part.count, instances.count);
    }
}

void SceneRenderer::setWorld(const World& world)
{
    auto uploadInstances = [](Instances& group, const std::vector<Instance>& data) {
        group.count = static_cast<GLsizei>(data.size());
        glBindBuffer(GL_ARRAY_BUFFER, group.vbo);
        glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(Instance), data.data(), GL_STATIC_DRAW);
    };

    std::vector<Instance> houses;
    for (const auto& h : world.houses())
        houses.push_back({h.position, h.yaw});
    uploadInstances(buildings, houses);

    std::unordered_map<DecorationType, std::vector<Instance>> byType;
    for (const auto& [type, placement] : world.decorations())
        byType[type].push_back({placement.position, placement.yaw});
    for (auto& [type, group] : groups)
        uploadInstances(group, byType[type]);

    glUseProgram(program);
    std::array<float, 3 * World::houseCount> lights{};
    for (int i = 0; i < World::houseCount; ++i)
    {
        const auto center = world.houses()[i].toWorld(bulbCenter);
        lights[3*i] = center.x;
        lights[3*i+1] = center.y;
        lights[3*i+2] = center.z;
    }
    glUniform3fv(lightsLocation, World::houseCount, lights.data());
}

void SceneRenderer::render(sf::Vector3f shipPosition, float shipYaw) const
{
    glUniform1f(timeLocation, windClock.getElapsedTime().asSeconds());
    glUniform1i(instancedLocation, GL_TRUE);
    drawInstances(house, buildings);
    drawInstances(lamp, buildings);
    for (const auto& [type, group] : groups)
        drawInstances(decorations.at(type), group, type == DecorationType::Tree ? 2.84f : 0.f);

    glUniform1i(instancedLocation, GL_FALSE);
    drawObject(ground);
    drawObject(tree, {}, 0, 5.76f);
    drawObject(gift);
    drawObject(airship, shipPosition, shipYaw);
}

SceneRenderer::~SceneRenderer()
{
    auto release = [](const Object& object) {
        for (const auto& part : object)
        {
            glDeleteBuffers(1, &part.vbo);
            glDeleteVertexArrays(1, &part.vao);
        }
    };
    for (auto object : {&ground, &airship, &tree, &gift, &house, &lamp})
        release(*object);
    for (const auto& [type, object] : decorations)
        release(object);
    glDeleteBuffers(1, &buildings.vbo);
    for (const auto& [type, group] : groups)
        glDeleteBuffers(1, &group.vbo);
    for (const auto& [path, texture] : textures)
        glDeleteTextures(1, &texture);
}
