#pragma once
#include <SFML/Graphics.hpp>
#include <entt/entt.hpp>
#include <cmath>
#include "components/Components.hpp"

class PlayerInputSystem
{
private: 
    bool m_qWasDown=false;


public:

    void update(entt::registry&, float dt, sf::RenderWindow&, sf::View&, entt::entity localPlayer);
};
