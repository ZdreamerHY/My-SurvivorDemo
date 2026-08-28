#pragma once
#include <entt/entt.hpp>
#include <components/Components.hpp>
#include <SFML/Graphics.hpp>
#include <systems/PlayerInputSystem.hpp>
#include <core/AudioManager.hpp>

class CombatSystem
{
private:
    uint32_t m_nextId=20000;


public:
    void update(entt::registry& reg,float dt,AudioManager& audioManager);

    void fireOpen(entt::registry& reg,Weapon& weapon,sf::Vector2f origin, sf::Vector2f aimTarget);

};