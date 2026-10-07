#include <entt/entt.hpp>
#include <SFML/Graphics.hpp>
#include <components/Components.hpp>
#include <systems/CollisionSystem.hpp>
#include <cmath>
#include <systems/LifeTimeSystem.hpp>
#include <core/AudioManager.hpp>
#include <utils/SpatialGrid.hpp>


void CollisionSystem::tickInvincible(entt::registry& reg,float dt)
{
    auto view=reg.view<PlayerTag>();
    for(auto [entity,player]:view.each())
    {
        player.invincibleTimer-=dt;
        player.invincibleTimer=std::max(0.0f,player.invincibleTimer);
    }
}


void CollisionSystem::update(entt::registry& reg,float dt,LifeTimeSystem& m_lifeTime,AudioManager& audioManager,SpatialGrid& m_grid)
{   
    tickInvincible(reg,dt);

    auto playerView=reg.view<PlayerTag,Transform,Collision,Health>();
    auto enemyView=reg.view<EnemyTag,Transform,Collision,Health>(entt::exclude<Dormant>);
    auto bulletView=reg.view<Projectile,Transform,Collision>(entt::exclude<Dormant>);


    m_stats = {};
    if (m_mode == Mode::Grid) {
        m_grid.clear();
        m_grid.insert(reg);
    } else if (m_mode == Mode::LegacyGrid) {
        m_legacyGrid.clear();
        m_legacyGrid.insert(reg);
    }


    //敌人与玩家碰撞
    sf::Vector2f pPos;
    float pRadius;
    for(auto [entity,player,playerPos,playerRadius,playerHealth]:playerView.each())
    {       
        for(auto [entity,enemy,enemyPos,enemyRadius,enemyHealth]:enemyView.each())
        {
            sf::Vector2f ePos=enemyPos.position;
            float eRadius=enemyRadius.radius;
            pPos=playerPos.position;
            pRadius=playerRadius.radius;
            if(player.invincibleTimer==0.0f&&(ePos-pPos).length()<=(eRadius+pRadius))
            {
                player.invincibleTimer=invincibleDuration;
                playerHealth.currentHealth-=enemy.damage;
                playerHealth.currentHealth=std::max(0,playerHealth.currentHealth);
                if(playerHealth.currentHealth==0) 
                {
                    audioManager.playPlayerDie();
                    player.isAlive=false;
                } 
            }
        }
    }
    
    
    //敌人与子弹碰撞
    std::vector<entt::entity> result;
    for(auto [bulletEntity,bullet,transform,collision]: bulletView.each())
    {
        const auto checkEnemy = [&](entt::entity enemyEntity) {
            ++m_stats.candidates;
            auto& enemyPos    = reg.get<Transform>(enemyEntity);
            auto& enemyRadius = reg.get<Collision>(enemyEntity);
            auto& enemyHealth = reg.get<Health>(enemyEntity);
            auto& enemyTag    = reg.get<EnemyTag>(enemyEntity);   


            if ((enemyPos.position - transform.position).length() <= (enemyRadius.radius + collision.radius))
            {
                if (enemyHealth.currentHealth <= 0) return;   // 防同帧重复结算
                ++m_stats.hits;
                enemyHealth.currentHealth -= bullet.damage;
                enemyHealth.currentHealth = std::max(0, enemyHealth.currentHealth);
                if (enemyHealth.currentHealth == 0)
                {
                    m_lifeTime.requestDestroy(enemyEntity);
                    audioManager.playEnemyDie();
                    killNum++;
                    for (auto [entity, player, p, r, hp] : playerView.each())
                        player.currentExp += enemyTag.xpDrop;
                }
                m_lifeTime.requestDestroy(bulletEntity);
            }
        };
        if (m_mode == Mode::Naive) {
            for (auto enemy : enemyView) checkEnemy(enemy);
        } else {
            if (m_mode == Mode::LegacyGrid) m_legacyGrid.searchNeighbors(transform.position,result);
            else m_grid.searchNeighbors(transform.position,result,collision.radius);
            for (auto enemy : result) checkEnemy(enemy);
        }
    }
}
