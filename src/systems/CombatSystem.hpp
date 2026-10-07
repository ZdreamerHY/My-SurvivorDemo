#pragma once
#include <components/Components.hpp>
#include <core/AudioManager.hpp>
#include <utils/EntityPool.hpp>
class CombatSystem {
public:
    void update(entt::registry& reg, float dt, AudioManager& audio, EntityPool& pool);
    void fireOpen(entt::registry& reg, Weapon& weapon, sf::Vector2f origin,
                  sf::Vector2f aimTarget, EntityPool& pool);
};
