#pragma once
#include <SFML/System/Vector3.hpp>

struct FlightInput
{
    float turn, thrust, lift;
};

struct Camera
{
    sf::Vector3f position, target, up;
};

struct Airship
{
    sf::Vector3f position{0, 5, 10};
    float yaw = 0;

    sf::Vector3f forward() const;
    void update(FlightInput input, float dt);
    Camera camera(bool aiming) const;
};
