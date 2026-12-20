#include "SceneRenderer.h"
#include <SFML/System/Time.hpp>
#include <array>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <numbers>
#include <sstream>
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
GLuint createShaderProgram()
{
    std::ifstream vertFile("shaders/model.vert"), fragFile("shaders/model.frag");
    if (!vertFile || !fragFile)
        throw std::runtime_error("Cannot open shader files");

    std::ostringstream vertStream, fragStream;
    vertStream << vertFile.rdbuf();
    fragStream << fragFile.rdbuf();
    const std::string vertCode = vertStream.str();
    const std::string fragCode = fragStream.str();
    const char* vertSource = vertCode.c_str();
    const char* fragSource = fragCode.c_str();

    GLint success = GL_FALSE;
    char log[2048]{};
    GLuint vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vertSource, nullptr);
    glCompileShader(vertex);
    glGetShaderiv(vertex, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(vertex, sizeof(log), nullptr, log);
        glDeleteShader(vertex);
        throw std::runtime_error(std::string("model.vert: ") + log);
    }

    GLuint fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fragSource, nullptr);
    glCompileShader(fragment);
    glGetShaderiv(fragment, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        glGetShaderInfoLog(fragment, sizeof(log), nullptr, log);
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        throw std::runtime_error(std::string("model.frag: ") + log);
    }

    GLuint program = glCreateProgram();
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    glDeleteShader(vertex);
    glDeleteShader(fragment);

    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success)
    {
        glGetProgramInfoLog(program, sizeof(log), nullptr, log);
        glDeleteProgram(program);
        throw std::runtime_error(std::string("Shader link failed: ") + log);
    }
    return program;
}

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

const sf::Vector3f bulbCenter{0.73f, 1.472f, 2.55f};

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
            if (j < stacks-1)
                mesh.vertices.insert(mesh.vertices.end(), {a,b,c});
            if (j > 0)
                mesh.vertices.insert(mesh.vertices.end(), {a,c,d});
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

        glEnableVertexAttribArray(3);
        glVertexAttribDivisor(3, 1);

        glEnableVertexAttribArray(4);
        glVertexAttribDivisor(4, 1);
    }
}
}

SceneRenderer::SceneRenderer()
{
    glEnable(GL_DEPTH_TEST);
    glClearColor(.13f, .21f, .32f, 1);

    ground = {assets.upload(makeGround())};
    airship = assets.loadObject("vintage_airship/vintage_airship.obj");
    tree = assets.loadObject("christmas-tree-3d-scan/Christmas Tree Color mm.obj");
    gift = assets.loadObject("gift/gift.obj");
    parcel = assets.loadObject("parcel/parcel.obj");
    house = assets.loadObject("snowy_wooden_hut/snowy_wooden_hut.obj");
    using enum DecorationType;
    auto add = [&](DecorationType type, const std::string& name) {
        decorations.emplace(type, assets.loadObject("decorations/pack/" + name + ".obj"));
    };
    add(Snowman, "Character_Snowman");
    add(Reindeer, "Character_Reindeer");
    add(Elf, "Character_Elf");
    add(Gingerbread, "Character_Gingerbread");
    add(Santa, "Character_Santa");
    add(Tree, "Environment_ChristmasTree");
    lamp = assets.loadObject("decorations/pack/Prop_CandyCane.obj");
    lamp.push_back(assets.upload(makeBulb()));
    add(Sleigh, "Vehicle_SantaSleigh");
    decorations.emplace(Carousel, assets.loadObject("decorations/carousel/carousel.obj"));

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

    program = createShaderProgram();
    try
    {
        auto location = [this](const char* name) {
            GLint id = glGetUniformLocation(program, name);
            if (id < 0)
                throw std::runtime_error(std::string("Missing uniform: ") + name);
            return id;
        };
        instancedLocation = location("instanced");
        offsetLocation = location("offset");
        yawLocation = location("yaw");
        lightsLocation = location("lampPositions[0]");
        timeLocation = location("windTime");
        treeHeightLocation = location("treeHeight");
        aspectLocation = location("aspect");
        cameraPositionLocation = location("cameraPosition");
        cameraTargetLocation = location("cameraTarget");
        cameraUpLocation = location("cameraUp");
        hasTextureLocation = location("hasTexture");
        hasNormalMapLocation = location("hasNormalMap");
        diffuseLocation = location("diffuse");
        emissionLocation = location("emission");

        glUseProgram(program);
        glUniform1i(location("uTexture"), 0);
        glUniform1i(location("uNormalMap"), 1);
    }
    catch (...)
    {
        glUseProgram(0);
        glDeleteProgram(program);
        throw;
    }
}

SceneRenderer::~SceneRenderer()
{
    glUseProgram(0);
    glDeleteProgram(program);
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
    if (!instances.count)
        return;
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

void SceneRenderer::render(const World& world, const Airship& ship, const Camera& camera,
                           unsigned width, unsigned height)
{
    glUseProgram(program);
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
