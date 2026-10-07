#include <algorithm>
#include <iostream>
#include <random>
#include <set>
#include <stdexcept>
#include <systems/CollisionSystem.hpp>
#include <systems/CombatSystem.hpp>
#include <systems/EnemySpawnSystem.hpp>
#include <systems/EnemyAISystem.hpp>
#include <systems/MovementSystem.hpp>
#include <utils/TextureCache.hpp>

void require(bool value, const char* message) {
    if (!value) throw std::runtime_error(message);
}
std::size_t active(entt::registry& reg, PoolKind kind) {
    std::size_t count = 0;
    for (auto [e, member] : reg.view<PoolMember>(entt::exclude<Dormant>).each())
        if (member.kind == kind) ++count;
    return count;
}
void poolResetAndIsolation(const sf::Texture& texture) {
    entt::registry reg;
    EntityPool pool(reg, 4, 4);
    auto e = pool.acquireEnemy({100, 200}, texture);
    const auto id = reg.get<NetworkId>(e).id;
    reg.get<Health>(e).currentHealth = 0;
    reg.get<EnemyTag>(e).damage = 999;
    reg.get<EnemyTag>(e).xpDrop = 12;
    reg.get<EnemyTag>(e).targetPlayer = e;
    reg.get<Transform>(e).rotation = 20;
    reg.get<Transform>(e).scale = 5;
    reg.get<Velocity>(e).direction = {1, 1};
    reg.get<Renderable>(e).sprite.setColor(sf::Color::Red);
    reg.get<Renderable>(e).sprite.setRotation(sf::degrees(90));
    require(pool.release(e) && pool.release(e), "duplicate release not idempotent");
    require(pool.idle(PoolKind::Enemy) == 1, "duplicate free-list entry");
    require(!reg.all_of<NetworkId>(e), "dormant entity leaked into snapshot");
    const auto before = reg.get<Transform>(e).position;
    MovementSystem{}.update(reg, 1.f);
    EnemyAISystem{}.update(reg, 1.f);
    require(reg.get<Transform>(e).position == before, "dormant entity moved");
    require(active(reg, PoolKind::Enemy) == 0, "dormant entity is active");
    auto bullet = pool.acquireProjectile({0, 0}, {1, 0}, 99, texture);
    require(bullet != e, "enemy reused as projectile");
    auto reused = pool.acquireEnemy({20, 40}, texture);
    require(reused == e, "entity handle not reused");
    require(reg.get<NetworkId>(e).id != id, "network identity reused");
    require(reg.get<Health>(e).currentHealth == 100 && reg.get<Health>(e).alive, "health not reset");
    const auto& tag = reg.get<EnemyTag>(e);
    require(tag.targetPlayer == entt::null && tag.damage == 10 && tag.xpDrop == 1, "enemy tag not reset");
    const auto& transform = reg.get<Transform>(e);
    require(transform.position == sf::Vector2f(20, 40) && transform.prePosition == transform.position
        && transform.rotation == 0 && transform.scale == 1, "transform not reset");
    require(reg.get<Velocity>(e).direction == sf::Vector2f(0, 0), "velocity not reset");
    const auto& sprite = reg.get<Renderable>(e).sprite;
    require(sprite.getColor() == sf::Color::White && sprite.getRotation().asDegrees() == 0, "sprite state not reset");
    pool.release(bullet);
    auto b2 = pool.acquireProjectile({10, 20}, {0, 1}, 7, texture);
    require(b2 == bullet && reg.get<Projectile>(b2).damage == 7
        && reg.get<Projectile>(b2).lifeTime == 3.f, "projectile not reset");
}
void poolBoundsAndRestart(const sf::Texture& texture) {
    entt::registry reg;
    EntityPool pool(reg, 2, 3);
    pool.prewarm(PoolKind::Enemy, 10, texture);
    pool.prewarm(PoolKind::Projectile, 10, texture);
    require(pool.stats().created == 5 && pool.idle(PoolKind::Enemy) == 2
        && pool.idle(PoolKind::Projectile) == 3, "prewarm/cap mismatch");
    std::vector<entt::entity> enemies;
    for (int i = 0; i < 7; ++i) enemies.push_back(pool.acquireEnemy({0, 0}, texture));
    const auto oldId = reg.get<NetworkId>(enemies.back()).id;
    for (auto e : enemies) pool.release(e);
    require(pool.idle(PoolKind::Enemy) == 2 && pool.stats().discarded == 5, "retained pool unbounded");
    LifeTimeSystem life;
    auto oldBullet = pool.acquireProjectile({0, 0}, {0, 0}, 3, texture);
    life.requestDestroy(oldBullet);
    life.reset(); pool.reset(); reg.clear();
    auto fresh = pool.acquireProjectile({0, 0}, {0, 0}, 4, texture);
    life.update(reg, 0.f, pool);
    require(reg.valid(fresh) && !reg.all_of<Dormant>(fresh), "stale destroy survived restart");
    require(reg.get<NetworkId>(fresh).id > oldId, "network ID sequence reset at restart");
    require(pool.idle(PoolKind::Enemy) == 0, "stale free-list survived restart");
}
void lifetimeAndCollision(const sf::Texture& texture) {
    entt::registry reg;
    EntityPool pool(reg);
    LifeTimeSystem life;
    auto player = reg.create();
    reg.emplace<PlayerTag>(player, 200.f, 0.f, true);
    reg.emplace<Transform>(player, sf::Vector2f{2000, 2000});
    reg.emplace<Collision>(player, 16.f);
    reg.emplace<Health>(player, 100, 100, true);
    auto enemy = pool.acquireEnemy({1000, 1000}, texture);
    auto bullet = pool.acquireProjectile({1000, 1000}, {0, 0}, 100, texture);
    CollisionSystem collision;
    SpatialGrid grid({4000, 4000}, 200);
    AudioManager audio;
    collision.update(reg, 0, life, audio, grid);
    life.update(reg, 4.f, pool); // Bullet queued by both impact and expiry.
    require(collision.getKillNum() == 1 && reg.get<PlayerTag>(player).currentExp == 1, "kill/XP mismatch");
    require(reg.all_of<Dormant>(enemy) && reg.all_of<Dormant>(bullet), "impact entities not recycled");
    require(pool.idle(PoolKind::Projectile) == 1, "impact + expiry recycled twice");
    collision.update(reg, 0, life, audio, grid);
    require(collision.stats().candidates == 0, "dormant objects collided");
    auto b = pool.acquireProjectile({0, 0}, {0, 0}, 10, texture);
    life.update(reg, 3.1f, pool);
    require(reg.all_of<Dormant>(b), "projectile expiry not recycled");
    auto ordinary = reg.create(); life.requestDestroy(ordinary);
    life.update(reg, 0, pool);
    require(!reg.valid(ordinary), "non-pooled destruction broken");
}
void actualSpawnAndWeapons(const sf::Texture& texture) {
    entt::registry reg;
    EntityPool pool(reg);
    EnemySpawnSystem spawn;
    spawn.update(reg, 1.1f, pool);
    require(active(reg, PoolKind::Enemy) == 1, "spawn bypassed pool");
    CombatSystem combat;
    Weapon weapon{0.4f, 0.f, 25, Pistol};
    combat.fireOpen(reg, weapon, {100, 100}, {200, 100}, pool);
    weapon.type = Shotgun;
    combat.fireOpen(reg, weapon, {100, 100}, {200, 100}, pool);
    require(active(reg, PoolKind::Projectile) == 4, "pistol/shotgun count mismatch");
    std::set<std::uint32_t> ids;
    for (auto [e, id] : reg.view<NetworkId>().each()) require(ids.insert(id.id).second, "shared ID collision");
    // Several reuse cycles should stop creating new ECS objects at the high-water mark.
    std::vector<entt::entity> objects;
    for (int cycle = 0; cycle < 50; ++cycle) {
        for (int i = 0; i < 32; ++i) objects.push_back(pool.acquireProjectile({0, 0}, {1, 0}, 5, texture));
        for (auto e : objects) pool.release(e);
        objects.clear();
    }
    require(pool.stats().created == 37 && pool.stats().reused == 49 * 32, "pool reuse did not stabilize");
}
void gridMatchesBruteForce() {
    entt::registry reg;
    SpatialGrid grid({4000, 4000}, 200);
    std::mt19937 rng(20261007);
    std::uniform_real_distribution<float> pos(-1500.f, 6500.f), radius(0.f, 500.f);
    for (int i = 0; i < 800; ++i) {
        auto e = reg.create();
        reg.emplace<EnemyTag>(e);
        reg.emplace<Transform>(e, sf::Vector2f{pos(rng), pos(rng)});
        reg.emplace<Collision>(e, radius(rng));
        if (i % 13 == 0) reg.emplace<Dormant>(e);
    }
    // Exact boundary and a collision spanning more than the old 3x3 cells.
    auto e = reg.create();
    reg.emplace<EnemyTag>(e); reg.emplace<Transform>(e, sf::Vector2f{400.f, 0.f});
    reg.emplace<Collision>(e, 400.f);
    grid.insert(reg);
    std::vector<entt::entity> candidates;
    for (int i = 0; i < 302; ++i) {
        const sf::Vector2f p = i == 300 ? sf::Vector2f{0, 0} : i == 301 ? sf::Vector2f{-200, -200}
                                                                 : sf::Vector2f{pos(rng), pos(rng)};
        const float r = i >= 300 ? 0.f : radius(rng);
        std::set<entt::entity> expected, actual;
        for (auto [enemy, tag, t, c] : reg.view<EnemyTag, Transform, Collision>(entt::exclude<Dormant>).each())
            if ((t.position - p).length() <= r + c.radius) expected.insert(enemy);
        grid.searchNeighbors(p, candidates, r);
        require(std::set<entt::entity>(candidates.begin(), candidates.end()).size() == candidates.size(), "duplicate grid candidates");
        for (auto enemy : candidates) {
            const auto& t = reg.get<Transform>(enemy);
            if ((t.position - p).length() <= r + reg.get<Collision>(enemy).radius) actual.insert(enemy);
        }
        require(expected == actual, "grid missed a collision");
    }
    bool rejected = false;
    try { SpatialGrid invalid({4000, 4000}, 0); } catch (const std::invalid_argument&) { rejected = true; }
    require(rejected, "zero cell size accepted");
}
int main() {
    try {
        const auto& texture = TextureCache::get("assets/textures/enemy.png");
        poolResetAndIsolation(texture); std::cout << "PASS pool state reset and dormant isolation\n";
        poolBoundsAndRestart(texture); std::cout << "PASS prewarm, retention limits and restart\n";
        lifetimeAndCollision(texture); std::cout << "PASS collision, XP, duplicate recycle and expiry\n";
        actualSpawnAndWeapons(texture); std::cout << "PASS spawning, weapons, IDs and 50 reuse cycles\n";
        gridMatchesBruteForce(); std::cout << "PASS grid vs brute force: 302 queries, 801 enemies\n";
        return 0;
    } catch (const std::exception& e) { std::cerr << "FAIL " << e.what() << '\n'; return 1; }
}
