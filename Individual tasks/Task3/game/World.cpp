#include "World.h"
#include <cmath>
#include <numbers>
#include <random>
#include <stdexcept>

sf::Vector3f Placement::toWorld(sf::Vector3f local) const
{
    const float c = std::cos(yaw), s = std::sin(yaw);
    return position + sf::Vector3f{c*local.x + s*local.z, local.y, -s*local.x + c*local.z};
}

World::World(unsigned seed)
{
    generate(seed);
}

void World::generate(unsigned seed)
{
    std::mt19937 rng(seed);
    auto random = [&](float low, float high) {
        return std::uniform_real_distribution<float>(low, high)(rng);
    };

    constexpr float pi = std::numbers::pi_v<float>;
    constexpr float sector = 2 * pi / houseCount;
    constexpr float gap = 0.6f;

    std::vector<Placement> occupied = {{{0, 0, 0}, 0, 3.8f}};
    auto place = [&](float angle, float distance, float radius) {
        sf::Vector3f position{distance * std::sin(angle), 0, distance * std::cos(angle)};
        for (const auto& other : occupied)
        {
            float clearance = radius + other.radius + gap;
            if ((position - other.position).lengthSquared() < clearance * clearance)
                return false;
        }
        occupied.push_back({position, angle + pi + random(-0.25f, 0.25f), radius});
        return true;
    };

    auto sample = [&](float center, float spread, float nearRadius, float farRadius, float radius) {
        for (int attempt = 0; attempt < 256; ++attempt)
        {
            float angle = center + random(-spread, spread);
            if (place(angle, random(nearRadius, farRadius), radius))
                return occupied.back();
        }
        throw std::runtime_error("Cannot find free space for village object");
    };

    parcels_.clear();
    gifts_.clear();
    houses_.clear();
    decorations_.clear();

    float start = random(0, 2 * pi);
    for (int i = 0; i < houseCount; ++i)
        houses_.push_back(sample(start + i * sector, 0.1f * sector, 18, 29, 3.3f));

    auto scatter = [&](DecorationType type, int count, float radius, float inner, float outer) {
        for (int i = 0; i < count; ++i)
            decorations_.push_back({type, sample(0, pi, inner, outer, radius)});
    };

    using enum DecorationType;
    scatter(Carousel,    2, 3.1f,  8, 10);
    scatter(Sleigh,      2, 1.9f,  7, 23);
    scatter(Tree,       15, 1.2f,  9, 32);
    scatter(Snowman,     6, 1.05f, 6, 28);
    scatter(Reindeer,    5, 1.0f,  6, 26);
    scatter(Santa,       2, 1.1f,  6, 18);
    scatter(Elf,         4, 0.6f,  6, 22);
    scatter(Gingerbread, 4, 0.7f,  6, 24);
}
