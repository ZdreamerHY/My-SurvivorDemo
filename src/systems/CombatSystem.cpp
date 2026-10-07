#include <systems/CombatSystem.hpp>
#include <utils/TextureCache.hpp>

void CombatSystem::update(entt::registry& reg, float dt, AudioManager& audio, EntityPool& pool) {
    for (auto [e, player, weapon, pos, input] : reg.view<PlayerTag, Weapon, Transform, InputState>().each()) {
        weapon.cdTimer += dt;
        if (weapon.cdTimer >= weapon.cooldown && input.fire) {
            weapon.cdTimer = 0;
            fireOpen(reg, weapon, pos.position, input.aimTarget, pool);
            audio.playFire();
            input.fire = false;
        }
    }
}
void CombatSystem::fireOpen(entt::registry&, Weapon& weapon, sf::Vector2f origin,
                            sf::Vector2f aimTarget, EntityPool& pool) {
    auto dir = aimTarget - origin;
    const float length = dir.length();
    if (length > 0) dir /= length;
    const auto& texture = TextureCache::get("assets/textures/ShockWave2.png");
    if (weapon.type == Pistol) pool.acquireProjectile(origin, dir, weapon.damage, texture);
    else if (weapon.type == Shotgun) {
        for (int i = -1; i <= 1; ++i)
            pool.acquireProjectile(origin, dir.rotatedBy(sf::degrees(15.f * i)), weapon.damage, texture);
    }
}
