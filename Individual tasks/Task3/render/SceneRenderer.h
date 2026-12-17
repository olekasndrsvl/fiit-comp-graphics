#pragma once
#include "GpuAssets.h"
#include "ShaderProgram.h"
#include "game/World.h"
#include "game/Airship.h"
#include <SFML/System/Clock.hpp>

class SceneRenderer
{
public:
    SceneRenderer();
    SceneRenderer(const SceneRenderer&) = delete;
    SceneRenderer& operator=(const SceneRenderer&) = delete;
    void setWorld(const World& world);
    void render(const World& world, const Airship& ship, const Camera& camera, unsigned width, unsigned height);

private:
    struct Instances
    {
        GLuint vbo = 0;
        GLsizei count = 0;
    };
    static void uploadInstances(Instances& group, const std::vector<Placement>& placements);
    Instances buildings, presents;
    std::unordered_map<DecorationType, Instances> groups;

    sf::Clock windClock;
    GpuAssets assets;
    ShaderProgram program{"shaders/model.vert", "shaders/model.frag"};
    const GLint instancedLocation = program.location("instanced");
    const GLint offsetLocation = program.location("offset");
    const GLint yawLocation = program.location("yaw");
    const GLint lightsLocation = program.location("lampPositions[0]");
    const GLint timeLocation = program.location("windTime");
    const GLint treeHeightLocation = program.location("treeHeight");
    const GLint aspectLocation = program.location("aspect");
    const GLint cameraPositionLocation = program.location("cameraPosition");
    const GLint cameraTargetLocation = program.location("cameraTarget");
    const GLint cameraUpLocation = program.location("cameraUp");
    const GLint hasTextureLocation = program.location("hasTexture");
    const GLint hasNormalMapLocation = program.location("hasNormalMap");
    const GLint diffuseLocation = program.location("diffuse");
    const GLint emissionLocation = program.location("emission");

    Object ground, airship, tree, gift, parcel, house, lamp;
    std::unordered_map<DecorationType, Object> decorations;

    void bindPart(const Part& part) const;
    void drawInstances(const Object& model, const Instances& instances, float treeHeight = 0) const;
    void drawObject(const Object& model, sf::Vector3f position = {}, float yaw = 0,
                    float treeHeight = 0) const;
};
