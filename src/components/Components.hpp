#pragma once
#include <entt/entt.hpp>
#include <SFML/Graphics.hpp>

// Pooled entities retain their components but must not participate in systems.
struct Dormant {};


enum WeaponType {Pistol,Shotgun};

/*位置*/
struct Transform
{
    sf::Vector2f position{};
    sf::Vector2f prePosition{};
    float rotation=0.0f;
    float scale=1.0f;
};


/*方向与速率*/
struct Velocity
{
    sf::Vector2f direction{};
    float moveSpeed=0.0f;
};


/*血量*/
struct Health
{
    int maxHealth;
    int currentHealth;
    bool alive;
};


/*渲染外观*/
struct Renderable
{
    sf::Sprite sprite;
    explicit Renderable(const sf::Texture& tex) : sprite(tex) {}        //添加一个接受纹理的构造函数
};


/*角色标记*/
struct PlayerTag
{
    float speed=200.0f;
    float invincibleTimer=0.0f;                 //无敌帧计时器
    bool isAlive=false;

    int currentExp=0;
    int currentLevel=1;
    int expToNext=5;
};


/*怪物标记*/
struct EnemyTag
{
    int xpDrop=1;
    int damage=10;
    entt::entity targetPlayer=entt::null;
};


/*碰撞*/
struct Collision
{
    float radius;
};


/*武器*/
struct Weapon
{

    float cooldown;
    float cdTimer;
    int damage=50;

    WeaponType type;
};


/*子弹*/
struct Projectile
{
    int damage;
    float lifeTime;
};


/*联机实体身份证*/
struct NetworkId
{
    uint32_t id;
};


/*输入状态*/
struct InputState
{
    sf::Vector2f moveDir{0.0,0.0};      //归一化移动方向
    bool fire=false;                    //本帧是否开火
    sf::Vector2f aimTarget{0.0,0.0};    //开火方向
    int weapon=Pistol;                  //当前武器类型
};
