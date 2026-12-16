#pragma once
#include <SFML/System/Vector3.hpp>
#include <SFML/System/Vector2.hpp>
#include <vector>
#include <string>

struct Vertex
{
    sf::Vector3f position;
    sf::Vector2f uv;
    sf::Vector3f normal;
};

struct Material
{
    sf::Vector3f diffuse{1, 1, 1};
    sf::Vector3f emission{};
    std::string diffuseMap;
    std::string normalMap;
};

struct Mesh
{
    Material material;
    std::vector<Vertex> vertices;
};

struct Model
{
    std::vector<Mesh> meshes;
};

Model loadObj(const std::string& path);
