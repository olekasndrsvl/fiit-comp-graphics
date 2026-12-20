#pragma once
#include "GpuAssets.h"
#include "game/World.h"
#include "game/Airship.h"
#include <SFML/System/Clock.hpp>

class SceneRenderer
{
public:
    SceneRenderer();
    ~SceneRenderer();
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
    GLuint program;
    GLint instancedLocation;
    GLint offsetLocation;
    GLint yawLocation;
    GLint lightsLocation;
    GLint timeLocation;
    GLint treeHeightLocation;
    GLint aspectLocation;
    GLint cameraPositionLocation;
    GLint cameraTargetLocation;
    GLint cameraUpLocation;
    GLint hasTextureLocation;
    GLint hasNormalMapLocation;
    GLint diffuseLocation;
    GLint emissionLocation;

    Object ground, airship, tree, gift, parcel, house, lamp;
    std::unordered_map<DecorationType, Object> decorations;

    void bindPart(const Part& part) const;
    void drawInstances(const Object& model, const Instances& instances, float treeHeight = 0) const;
    void drawObject(const Object& model, sf::Vector3f position = {}, float yaw = 0,
                    float treeHeight = 0) const;
};
