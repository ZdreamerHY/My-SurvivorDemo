#include <systems/LifeTimeSystem.hpp>
#include <components/Components.hpp>
void LifeTimeSystem::requestDestroy(entt::entity e) { toDestroy.push_back(e); }
void LifeTimeSystem::update(entt::registry& reg, float dt, EntityPool& pool) {
    for (auto [e, bullet] : reg.view<Projectile>(entt::exclude<Dormant>).each()) {
        bullet.lifeTime -= dt;
        if (bullet.lifeTime <= 0.f) requestDestroy(e);
    }
    for (auto e : toDestroy) {
        if (reg.valid(e) && !pool.release(e)) reg.destroy(e);
    }
    toDestroy.clear();
}
