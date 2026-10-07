#include <systems/EnemySpawnSystem.hpp>
#include <utils/Random.hpp>
#include <utils/TextureCache.hpp>

void EnemySpawnSystem::spawnEnemy(entt::registry& reg, EntityPool& pool) {
    const float angle = Random::range(0.f, 2.f * 3.1415926f);
    sf::Vector2f pos{};
    for (auto [e, player, transform] : reg.view<PlayerTag, Transform>().each()) pos = transform.position;
    pos += sf::Vector2f{1000.f * std::cos(angle), 1000.f * std::sin(angle)};
    pool.acquireEnemy(pos, TextureCache::get("assets/textures/enemy.png"));
}
void EnemySpawnSystem::update(entt::registry& reg, float dt, EntityPool& pool) {
    gameTime += dt;
    spawnTimer += dt;
    const float interval = std::max(0.2f, 1.f - gameTime * 0.01f);
    if (spawnTimer >= interval) {
        spawnTimer = 0;
        const int count = static_cast<int>(1 + gameTime * 0.05f);
        for (int i = 0; i < count; ++i) spawnEnemy(reg, pool);
    }
}
