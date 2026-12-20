#include "ObjLoader.h"
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <filesystem>
#include <unordered_map>

namespace
{
template<class T>
T lookup(const std::vector<T>& data, const std::string& token)
{
    size_t end;
    const int index = std::stoi(token, &end);
    if (!index || end != token.size())
        throw std::runtime_error("Invalid OBJ index");
    return data.at(index > 0 ? index - 1 : data.size() + index);
}

sf::Vector3f readVector(std::istream& line)
{
    sf::Vector3f v;
    if (!(line >> v.x >> v.y >> v.z))
        throw std::runtime_error("Invalid vector");
    return v;
}

using Materials = std::unordered_map<std::string, Material>;

std::string remainder(std::istream& input)
{
    std::string value;
    std::getline(input >> std::ws, value);
    value.erase(value.find_last_not_of(" \t\r") + 1);
    if (value.empty()) throw std::runtime_error("Missing name or path");
    return value;
}

void loadMtl(const std::filesystem::path& path, Materials& materials)
{
    std::ifstream file(path, std::ios::binary);
    if (!file) throw std::runtime_error("Cannot open " + path.string());
    Material* current = nullptr;
    for (std::string line; std::getline(file, line);)
    {
        std::istringstream input(line.substr(0, line.find('#')));
        std::string kind;
        input >> kind;
        if (kind == "newmtl")
            current = &materials[remainder(input)];
        else if (!current) continue;
        else if (kind == "Kd") current->diffuse = readVector(input);
        else if (kind == "Ke") current->emission = readVector(input);
        else if (kind == "map_Kd" || kind == "norm")
        {
            auto texture = (path.parent_path() / remainder(input)).string();
            if (kind == "map_Kd") current->diffuseMap = texture;
            else current->normalMap = texture;
        }
    }
}
}

Model loadObj(const std::string& path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
        throw std::runtime_error("Cannot open " + path);

    std::vector<sf::Vector3f> positions, normals;
    std::vector<sf::Vector2f> uvs;
    Model model;
    Materials materials;
    std::unordered_map<std::string, size_t> meshIndices;
    std::string materialName;
    std::vector<Vertex> face;
    std::string line;
    int number = 0;
    try
    {
        while (std::getline(file, line))
        {
            ++number;
            std::istringstream input(line.substr(0, line.find('#')));
            std::string kind;
            input >> kind;
            if (kind == "mtllib")
                loadMtl(std::filesystem::path(path).parent_path() / remainder(input), materials);
            else if (kind == "usemtl")
                materialName = remainder(input);
            else if (kind == "v")
                positions.push_back(readVector(input));
            else if (kind == "vn")
                normals.push_back(readVector(input));
            else if (kind == "vt")
            {
                sf::Vector2f uv;
                if (!(input >> uv.x >> uv.y))
                    throw std::runtime_error("Invalid UV");
                uvs.push_back(uv);
            }
            else if (kind == "f")
            {
                auto [it, added] = meshIndices.emplace(materialName, model.meshes.size());
                if (added)
                {
                    if (!materialName.empty() && !materials.contains(materialName))
                        throw std::runtime_error("Unknown material: " + materialName);
                    model.meshes.push_back({materials[materialName], {}});
                }
                auto& triangles = model.meshes[it->second].vertices;
                face.clear();
                for (std::string token; input >> token;)
                {
                    std::istringstream indices(token);
                    std::string p, t, n;
                    std::getline(indices, p, '/');
                    std::getline(indices, t, '/');
                    std::getline(indices, n);
                    Vertex v{};
                    v.position = lookup(positions, p);
                    if (!t.empty()) v.uv = lookup(uvs, t);
                    if (!n.empty()) v.normal = lookup(normals, n);
                    face.push_back(v);
                }
                if (face.size() < 3)
                    throw std::runtime_error("Incomplete face");

                for (size_t i = 2; i < face.size(); ++i)
                {
                    const auto a = face[0].position;
                    const auto normal = (face[i-1].position-a).cross(face[i].position-a);
                    if (normal.lengthSquared() == 0) continue;
                    for (auto v : {face[0], face[i-1], face[i]})
                    {
                        if (v.normal.lengthSquared() == 0)
                            v.normal = normal.normalized();
                        triangles.push_back(v);
                    }
                }
            }
        }
    }
    catch (const std::exception& e)
    {
        throw std::runtime_error(path + ":" + std::to_string(number) + ": " + e.what());
    }
    if (file.bad())
        throw std::runtime_error("Read error: " + path);
    std::erase_if(model.meshes, [](const Mesh& mesh) { return mesh.vertices.empty(); });
    if (model.meshes.empty())
        throw std::runtime_error("No triangles in " + path);
    return model;
}
