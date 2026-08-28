#pragma once
#include <entt/entt.hpp>
#include <SFML/Graphics.hpp>
#include <components/Components.hpp>
#include <systems/LifeTimeSystem.hpp>
#include <core/AudioManager.hpp>
#include <utils/SpatialGrid.hpp>

class CollisionSystem
{

private:
    float invincibleDuration=0.8f;                      //无敌帧持续时间

    void tickInvincible(entt::registry& reg,float dt);  //算玩家的无敌帧计时器

    int killNum=0;

    
public: 
    void update(entt::registry& reg,float dt,LifeTimeSystem& m_lifeTime,AudioManager& a,SpatialGrid& m_gird);
    int  getKillNum() {return killNum;}
    void setKillNum(int a) {killNum=a;} 
};
