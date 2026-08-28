#include <entt/entt.hpp>
#include <SFML/Graphics.hpp>
#include <systems/CombatSystem.hpp>
#include <components/Components.hpp>
#include <utils/TextureCache.hpp>
#include <core/AudioManager.hpp>

void CombatSystem::update(entt::registry& reg,float dt,AudioManager& audioManager)
{
    auto playerView=reg.view<PlayerTag,Weapon,Transform,InputState>();
    for(auto [entity,player,weapon,pos,input]:playerView.each())
    {
        weapon.cdTimer+=dt;
        if(weapon.cdTimer>=weapon.cooldown&&input.fire==true)
        {
            weapon.cdTimer=0;
            fireOpen(reg,weapon,pos.position,input.aimTarget);
            audioManager.playFire();
            input.fire=false;
        }
    }
}


void CombatSystem::fireOpen(entt::registry& reg,Weapon& weapon,sf::Vector2f origin,sf::Vector2f aimTarget)
{
    sf::Vector2f dir = aimTarget - origin;
    float length = std::sqrt(dir.x*dir.x + dir.y*dir.y);
    if(length > 0) dir /= length;

    if(weapon.type == Pistol)
    {
        auto bullet = reg.create();
        reg.emplace<Projectile>(bullet, weapon.damage, 3.0f);
        reg.emplace<Transform>(bullet, origin);
        reg.emplace<Velocity>(bullet, dir, 2000.0f);
        reg.emplace<Collision>(bullet, 16.0f);
        reg.emplace<NetworkId>(bullet, m_nextId++);
        reg.emplace<Renderable>(bullet, TextureCache::get("assets/textures/ShockWave2.png"));
        auto& ps = reg.get<Renderable>(bullet).sprite;
        sf::FloatRect b = ps.getLocalBounds();
        ps.setOrigin({b.size.x/2, b.size.y/2.f});
        ps.setScale({48.f/b.size.x, 48.f/b.size.y});
    }
    else if(weapon.type == Shotgun)
    {
        for(int i=-1;i<=1;i++)
        {
            auto bullet = reg.create();
            reg.emplace<Velocity>(bullet, dir.rotatedBy(sf::degrees(15.0f*i)), 2000.f);
            reg.emplace<Projectile>(bullet, weapon.damage, 3.0f);
            reg.emplace<Transform>(bullet, origin);
            reg.emplace<Collision>(bullet, 16.0f);
            reg.emplace<NetworkId>(bullet, m_nextId++);  
            reg.emplace<Renderable>(bullet, TextureCache::get("assets/textures/ShockWave2.png"));
            auto& ps = reg.get<Renderable>(bullet).sprite;
            sf::FloatRect b = ps.getLocalBounds();
            ps.setOrigin({b.size.x/2, b.size.y/2.f});
            ps.setScale({48.f/b.size.x, 48.f/b.size.y});
        }
    }
}

    
