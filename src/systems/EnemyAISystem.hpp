#include <SFML/Graphics.hpp>
#include <entt/entt.hpp>
#include "components/Components.hpp"


class EnemyAISystem
{
public:
    /*敌人的追踪AI*/
    void update(entt::registry& registry,float dt);
    
};