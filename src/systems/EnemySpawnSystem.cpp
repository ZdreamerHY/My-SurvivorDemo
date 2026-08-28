#include <SFML/Graphics.hpp>
#include <entt/entt.hpp>
#include <cmath>
#include "components/Components.hpp"
#include <random>
#include <utils/Random.hpp>
#include <utils/TextureCache.hpp>
#include "EnemySpawnSystem.hpp"


void EnemySpawnSystem::spawnEnemy(entt::registry& registry )
{
    auto entity=registry.create();


    //生成位置
    float angle=Random::range(0.0f,2*3.1415926f);
    float distance=1000.0f;
    sf::Vector2f pos;
    auto playerView=registry.view<PlayerTag,Transform>();
    for(auto[entity,player,transform]:playerView.each())
    {
        pos.x=transform.position.x;
        pos.y=transform.position.y;
    }
    pos=sf::Vector2f(pos.x+distance*cos(angle),pos.y+distance*sin(angle));

    registry.emplace<Transform>(entity,pos,pos);
    registry.emplace<Collision>(entity,16.0f);
    registry.emplace<EnemyTag>(entity);
    registry.emplace<Velocity>(entity ,sf::Vector2f{0.f, 0.f}, 50.f);
    registry.emplace<Health>(entity,100,100);
    registry.emplace<NetworkId>(entity, m_nextNetId++);
    registry.emplace<Renderable>(entity,TextureCache::get("assets/textures/enemy.png"));
    auto& ps=registry.get<Renderable>(entity).sprite;
    sf::FloatRect b=ps.getLocalBounds();
    ps.setOrigin({b.size.x/2.0f,b.size.y/2.0f});
    float target = 48.f;                            // 想要的角色边长
    ps.setScale({target / b.size.x, target / b.size.y});  // 缩放到目标大小
        
}


void EnemySpawnSystem::update(entt::registry& registry ,float dt)
{
    gameTime+=dt;

    float spawnInterval=std::max(0.2f,1.0f-gameTime*0.01f);
    spawnTimer+=dt;
    if(spawnTimer>=spawnInterval)
    {
        spawnTimer=0;
        int enemyCount=static_cast<int>(1+gameTime*0.05f);
        for(int i=0;i<enemyCount;i++)
        {
            spawnEnemy(registry);
        }
    }
}
