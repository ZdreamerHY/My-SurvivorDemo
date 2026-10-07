#include <SFML/Graphics.hpp>
#include <entt/entt.hpp>
#include "components/Components.hpp"
#include <systems/EnemyAISystem.hpp>
#include <random>

void EnemyAISystem::update(entt::registry& registry,float dt)
{
    std::vector<entt::entity> players;
    auto playerView=registry.view<PlayerTag,Transform>();
    for(auto [entity,player,pos] :playerView.each())
    {
        players.push_back(entity);
    }
    if(players.empty()) return;

     static std::mt19937 rng(std::random_device{}());   

    

    //获取敌人位置
    auto enemyView=registry.view<EnemyTag,Transform,Velocity>(entt::exclude<Dormant>);
    sf::Vector2f enemyPos;
    for(auto [enemyEntity,enemyTag,enemyPosition,vel]:enemyView.each())
    {
        // 还没锁定，或锁定的玩家失效了 → 随机挑一个
        if(enemyTag.targetPlayer == entt::null
           || !registry.valid(enemyTag.targetPlayer)
           || !registry.all_of<Transform>(enemyTag.targetPlayer))
        {
            std::uniform_int_distribution<int> d(0, (int)players.size()-1);
            enemyTag.targetPlayer = players[d(rng)];
        }

        sf::Vector2f targetPos=registry.get<Transform>(enemyTag.targetPlayer).position;
        enemyPos=enemyPosition.position;
        sf::Vector2f dir=targetPos-enemyPos;
        float length=std::sqrt(dir.x*dir.x+dir.y*dir.y);
        if(length>0)
        {
            dir/=length;
            vel.direction=dir;
        }
    }
}
