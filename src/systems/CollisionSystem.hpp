#pragma once
#include <entt/entt.hpp>
#include <SFML/Graphics.hpp>
#include <components/Components.hpp>
#include <systems/LifeTimeSystem.hpp>
#include <core/AudioManager.hpp>
#include <utils/SpatialGrid.hpp>

class CollisionSystem
{
public:
    enum class Mode { Naive, LegacyGrid, Grid };
    struct Stats { std::uint64_t candidates = 0, hits = 0; };
    void setMode(Mode mode) { m_mode = mode; }
    Mode mode() const { return m_mode; }
    const Stats& stats() const { return m_stats; }

private:
    Mode m_mode = Mode::Grid;
    Stats m_stats;
    LegacySpatialGrid m_legacyGrid;
    float invincibleDuration=0.8f;                      //无敌帧持续时间

    void tickInvincible(entt::registry& reg,float dt);  //算玩家的无敌帧计时器

    int killNum=0;

    
public: 
    void update(entt::registry& reg,float dt,LifeTimeSystem& m_lifeTime,AudioManager& a,SpatialGrid& m_gird);
    int  getKillNum() {return killNum;}
    void setKillNum(int a) {killNum=a;} 
};
