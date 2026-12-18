#include "World.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace
{
constexpr float gravity = 9.81f;
constexpr float halfHeight = 0.532f * Parcel::scale;

constexpr float houseHalfSize = 2.f;
constexpr float houseHeight = 2.f;

Placement giftPosition(std::size_t index)
{
    constexpr int perLayer = 16;
    constexpr float radius = 2.55f;
    const float angle = 2.f * std::numbers::pi_v<float> * (index % perLayer) / perLayer;
    const float y = 0.94f * (index / perLayer);
    return {{radius * std::sin(angle), y, radius * std::cos(angle)}, angle, 0.52f};
}
}

void World::dropParcel(sf::Vector3f position, float yaw)
{
    position.y -= 0.65f + halfHeight;
    if (position.y <= halfHeight) return;
    parcels_.push_back({position, yaw, 0.f});
}

void World::updateParcels(float dt)
{
    for (auto& parcel : parcels_)
    {
        parcel.position.y += parcel.velocityY * dt - 0.5f * gravity * dt * dt;
        parcel.velocityY -= gravity * dt;
    }

    std::erase_if(parcels_, [&](const Parcel& parcel) {
        for (const auto& house : houses_)
        {
            const auto delta = parcel.position - house.position;
            if (std::abs(delta.x) <= houseHalfSize &&
                std::abs(delta.z) <= houseHalfSize &&
                delta.y <= houseHeight)
            {
                gifts_.push_back(giftPosition(gifts_.size()));
                return true;
            }
        }
        return parcel.position.y <= halfHeight;
    });
}
