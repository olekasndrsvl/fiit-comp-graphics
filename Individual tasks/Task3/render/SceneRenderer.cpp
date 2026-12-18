#include "SceneRenderer.h"
#include <SFML/System/Time.hpp>
#include <array>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <stdexcept>

void SceneRenderer::bindPart(const Part& part) const
{
    glBindVertexArray(part.vao);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, part.texture);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, part.normalMap);
    glUniform1i(hasTextureLocation, part.texture != 0);
    glUniform1i(hasNormalMapLocation, part.normalMap != 0);
    glUniform3f(diffuseLocation, part.diffuse.x, part.diffuse.y, part.diffuse.z);
    glUniform3f(emissionLocation, part.emission.x, part.emission.y, part.emission.z);
}

namespace
{
Mesh makeGround()
{
    Mesh mesh;
    mesh.material.diffuseMap = "assets/snow.png";
    auto corner = [](float x, float z) {
        return Vertex{{x, -0.02f, z}, {x / 10.f, z / 10.f}, {0, 1, 0}};
    };
    const auto a = corner(-500, -500), b = corner(-500, 500);
    const auto c = corner(500, 500), d = corner(500, -500);
    mesh.vertices = {a, b, c, a, c, d};
    return mesh;
}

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

SceneRenderer::SceneRenderer()
{
    glEnable(GL_DEPTH_TEST);
    glClearColor(.13f, .21f, .32f, 1);
    program.use();
    glUniform1i(program.location("uTexture"), 0);
    glUniform1i(program.location("uNormalMap"), 1);

    ground = {assets.upload(makeGround())};
    airship = assets.loadObject("vintage_airship/vintage_airship.obj", {}, 0.154f, std::numbers::pi_v<float>);
    tree = assets.loadObject("christmas-tree-3d-scan/Christmas Tree Color mm.obj",
                      {-0.21f, 0, 0.90f}, 0.00255f, 0, true);
    gift = assets.loadObject("gift/gift.obj", {0, 0.38f, 0}, 0.35f);
    parcel = assets.loadObject("parcel/parcel.obj", {}, Parcel::scale);
    house = assets.loadObject("snowy_wooden_hut/snowy_wooden_hut.obj", {0, 0.08f, 0}, 0.53f);
    using enum DecorationType;
    auto add = [&](DecorationType type, const std::string& name, float scale) {
        decorations.emplace(type, assets.loadObject("decorations/pack/" + name + ".obj", {}, scale));
    };
    add(Snowman, "Character_Snowman", 1.2f);
    add(Reindeer, "Character_Reindeer", 1.2f);
    add(Elf, "Character_Elf", 1.4f);
    add(Gingerbread, "Character_Gingerbread", 1.3f);
    add(Santa, "Character_Santa", 1.2f);
    add(Tree, "Environment_ChristmasTree", 0.85f);
    lamp = assets.loadObject("decorations/pack/Prop_CandyCane.obj", lampBase, caneScale);
    lamp.push_back(assets.upload(makeBulb()));
    add(Sleigh, "Vehicle_SantaSleigh", 1.f);
    decorations.emplace(Carousel, assets.loadObject("decorations/carousel/carousel.obj", {}, 0.65f));

    presents.vbo = assets.createBuffer();
    attachInstances(gift, presents.vbo);
    buildings.vbo = assets.createBuffer();
    attachInstances(house, buildings.vbo);
    attachInstances(lamp, buildings.vbo);
    for (const auto& [type, model] : decorations)
    {
        auto& group = groups[type];
        group.vbo = assets.createBuffer();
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
        bindPart(part);
        glDrawArrays(GL_TRIANGLES, 0, part.count);
    }
}

void SceneRenderer::drawInstances(const Object& model, const Instances& instances, float treeHeight) const
{
    if (!instances.count) return;
    glUniform1f(treeHeightLocation, treeHeight);
    for (const auto& part : model)
    {
        bindPart(part);
        glDrawArraysInstanced(GL_TRIANGLES, 0, part.count, instances.count);
    }
}

void SceneRenderer::uploadInstances(Instances& group, const std::vector<Placement>& placements)
{
    std::vector<Instance> data;
    data.reserve(placements.size());
    for (const auto& p : placements)
        data.push_back({p.position, p.yaw});
    group.count = static_cast<GLsizei>(data.size());
    glBindBuffer(GL_ARRAY_BUFFER, group.vbo);
    glBufferData(GL_ARRAY_BUFFER, data.size() * sizeof(Instance), data.data(), GL_STATIC_DRAW);
}

void SceneRenderer::setWorld(const World& world)
{
    uploadInstances(buildings, world.houses());
    std::unordered_map<DecorationType, std::vector<Placement>> byType;
    for (const auto& [type, placement] : world.decorations())
        byType[type].push_back(placement);
    for (auto& [type, group] : groups)
        uploadInstances(group, byType[type]);

    program.use();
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

void SceneRenderer::render(const World& world, const Airship& ship, const Camera& camera,
                           unsigned width, unsigned height)
{
    program.use();
    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUniform1f(aspectLocation, static_cast<float>(width) / height);
    glUniform3f(cameraPositionLocation, camera.position.x, camera.position.y, camera.position.z);
    glUniform3f(cameraTargetLocation, camera.target.x, camera.target.y, camera.target.z);
    glUniform3f(cameraUpLocation, camera.up.x, camera.up.y, camera.up.z);

    glUniform1f(timeLocation, windClock.getElapsedTime().asSeconds());
    glUniform1i(instancedLocation, GL_TRUE);
    if (world.gifts().size() != static_cast<std::size_t>(presents.count))
        uploadInstances(presents, world.gifts());
    drawInstances(gift, presents);
    drawInstances(house, buildings);
    drawInstances(lamp, buildings);
    for (const auto& [type, group] : groups)
        drawInstances(decorations.at(type), group, type == DecorationType::Tree ? 2.84f : 0.f);

    glUniform1i(instancedLocation, GL_FALSE);
    drawObject(ground);
    drawObject(tree, {}, 0, 5.76f);
    for (const auto& box : world.parcels())
        drawObject(parcel, box.position, box.yaw);
    drawObject(airship, ship.position, ship.yaw);

    if (const GLenum error = glGetError())
        throw std::runtime_error("OpenGL error: " + std::to_string(error));
}
