#pragma once
#include <entt/entt.hpp>

class LifeTimeSystem
{
    std::vector<entt::entity> toDestroy;



public:
    void requestDestroy(entt::entity e);
    void update(entt::registry& reg,float dt);
};