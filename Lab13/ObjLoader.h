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

std::vector<Vertex> loadObj(const std::string& path);
