#pragma once
#include <SFML/Graphics.hpp>
#include <entt/entt.hpp>
#include <cmath>
#include "components/Components.hpp"

class MovementSystem
{
public:

    void update(entt::registry& registry,float dt);
};
