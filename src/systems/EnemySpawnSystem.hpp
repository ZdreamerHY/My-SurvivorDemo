#include <SFML/Graphics.hpp>
#include <entt/entt.hpp>
#include <cmath>
#include "components/Components.hpp"


class EnemySpawnSystem
{
private:

    float gameTime=0;       //游戏计时器
    float spawnTimer=0;       //刷怪计时器
    uint32_t m_nextNetId = 10000;   //错开号段

    /*敌人的创建*/
    void spawnEnemy(entt::registry& registry );
public:
    /*敌人的刷新逻辑*/
    void update(entt::registry& reg, float dt); 
};

