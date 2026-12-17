#pragma once
#include <GL/glew.h>
#include "World.h"
#include <SFML/System/Clock.hpp>
#include <unordered_map>
#include <string>

struct Mesh;

struct Part
{
    GLuint vao, vbo;
    GLsizei count;
    GLuint texture, normalMap;
    sf::Vector3f diffuse, emission;
};

using Object = std::vector<Part>;

class SceneRenderer
{
public:
    explicit SceneRenderer(GLuint program);
    ~SceneRenderer();
    SceneRenderer(const SceneRenderer&) = delete;
    SceneRenderer& operator=(const SceneRenderer&) = delete;
    void setWorld(const World& world);
    void render(sf::Vector3f shipPosition, float shipYaw) const;

private:
    struct Instances
    {
        GLuint vbo = 0;
        GLsizei count = 0;
    };
    Instances buildings;
    std::unordered_map<DecorationType, Instances> groups;

    sf::Clock windClock;
    GLuint program;
    GLint instancedLocation, offsetLocation, yawLocation, lightsLocation, timeLocation, treeHeightLocation;
    Object ground, airship, tree, gift, house, lamp;
    std::unordered_map<DecorationType, Object> decorations;
    std::unordered_map<std::string, GLuint> textures;

    GLuint loadTexture(const std::string& path);
    Part upload(const Mesh& mesh);
    Object makeGround();
    Object loadObject(const std::string& path, sf::Vector3f offset, float scale,
                      float yaw = 0, bool zUp = false);
    void drawInstances(const Object& model, const Instances& instances, float treeHeight = 0) const;
    void drawObject(const Object& model, sf::Vector3f position = {}, float yaw = 0,
                    float treeHeight = 0) const;
};
