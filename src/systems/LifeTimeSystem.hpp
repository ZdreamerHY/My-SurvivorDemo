#pragma once
#include <vector>
#include <utils/EntityPool.hpp>
class LifeTimeSystem {
    std::vector<entt::entity> toDestroy;
public:
    void requestDestroy(entt::entity e);
    void update(entt::registry& reg, float dt, EntityPool& pool);
    void reset() { toDestroy.clear(); }
};
