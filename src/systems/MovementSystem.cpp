#include <SFML/Graphics.hpp>
#include <entt/entt.hpp>
#include <cmath>
#include "components/Components.hpp"
#include <systems/MovementSystem.hpp>

void MovementSystem::update(entt::registry& registry,float dt)
{
    //防溢出屏幕
    const float maxWidth=4000;
    const float maxHeight=4000;
    const float radius=20;




    auto view=registry.view<Velocity,Transform>(entt::exclude<Dormant>);
    for(auto [entity,vel,pos]:view.each())
    {
        pos.prePosition=pos.position;
        pos.position+=vel.direction*vel.moveSpeed*dt;
        pos.position.x=std::clamp(pos.position.x,radius,maxWidth-radius);
        pos.position.y=std::clamp(pos.position.y,radius,maxHeight-radius);
    }
}
