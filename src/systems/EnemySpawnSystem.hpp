#pragma once
#include <utils/EntityPool.hpp>
class EnemySpawnSystem {
    float gameTime = 0.f;
    float spawnTimer = 0.f;
    void spawnEnemy(entt::registry& reg, EntityPool& pool);
public:
    void update(entt::registry& reg, float dt, EntityPool& pool);
    void reset() { gameTime = spawnTimer = 0.f; }
};
