#pragma once
#include <SFML/System/Vector3.hpp>
#include <vector>

struct Placement
{
    sf::Vector3f position;
    float yaw;
    float radius;

    sf::Vector3f toWorld(sf::Vector3f local) const;
};

enum class DecorationType
{
    Snowman, Reindeer, Elf, Gingerbread, Santa, Tree, Sleigh, Carousel
};

struct Decoration
{
    DecorationType type;
    Placement placement;
};

class World
{
public:
    static constexpr int houseCount = 12;
    explicit World(unsigned seed);
    void generate(unsigned seed);

    const std::vector<Placement>& houses() const { return houses_; }
    const std::vector<Decoration>& decorations() const { return decorations_; }

private:
    std::vector<Placement> houses_;
    std::vector<Decoration> decorations_;
};
