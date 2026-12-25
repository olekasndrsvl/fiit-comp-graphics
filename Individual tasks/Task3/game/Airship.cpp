#include "Airship.h"
#include <algorithm>
#include <cmath>

sf::Vector3f Airship::forward() const
{
    return {-std::sin(yaw), 0, -std::cos(yaw)};
}

void Airship::update(FlightInput input, float dt)
{
    yaw += input.turn * 1.5f * dt;
    position += forward() * (input.thrust * 6.f * dt);
    position.y = std::clamp(position.y + input.lift * 3.f * dt, 0.7f, 35.f);
}

Camera Airship::camera(bool aiming) const
{
    const sf::Vector3f up{0, 1, 0};
    const auto heading = forward();
    if (aiming)
    {
        const auto eye = position - up * 0.65f;
        return {eye, eye - up, heading};
    }
    return {position - heading * 10.f + up * 9.f, position + heading * 4.f, up};
}
