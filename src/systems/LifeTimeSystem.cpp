#include <entt/entt.hpp>
#include <systems/LifeTimeSystem.hpp>
#include <components/Components.hpp>



void LifeTimeSystem::requestDestroy(entt::entity e)
{
    toDestroy.push_back(e);
}


void LifeTimeSystem::update(entt::registry& reg,float dt)
{
    auto bulletView=reg.view<Projectile>();
    for(auto [entity,bullet]:bulletView.each())
    {
        bullet.lifeTime-=dt;
        if(bullet.lifeTime<=0.0f)
        {
            requestDestroy(entity);
        }
    }

    for(entt::entity e: toDestroy)
    {
        if(reg.valid(e)) reg.destroy(e);
    }

    toDestroy.clear();
    
}