#include <entt/entt.hpp>
#include <systems/LevelUpSystem.hpp>
#include <components/Components.hpp>
#include <random>

bool LevelUpSystem::update(entt::registry& reg,entt::entity localPlayer)
{
    if(localPlayer == entt::null || !reg.valid(localPlayer) || !reg.all_of<PlayerTag>(localPlayer))
        return false;
        auto& player =reg.get<PlayerTag>(localPlayer);
        if(player.currentExp>=player.expToNext)
        {
            return true;
        }
   

    return false;
}


void LevelUpSystem::rollUpgradeChoices(sf::RenderWindow& window)
{
    std::vector<UpgradeType> pool={damage,fire,moveSpeed,health};

    std::mt19937 rng(std::random_device{}());
    std::shuffle(pool.begin(),pool.end(),rng);
    m_choices.assign(pool.begin(),pool.begin()+3);

    float w=300,h=70,gap=20;
    float stackH = 3*h + 2*gap;                 // 250
    float startX = window.getSize().x / 2.f - w/2.f;     // 水平居中
    float startY = window.getSize().y / 2.f - stackH/2.f; // 垂直居中
    m_choiceRects.clear();
    for(int i=0;i<3;i++)
    {
        m_choiceRects.emplace_back(sf::Vector2f(startX,startY+i*(h+gap)),sf::Vector2f(w,h));
    }
}


void LevelUpSystem::applyUpgrade(entt::registry& reg,  UpgradeType t,entt::entity localPlayer)
{
    if(localPlayer == entt::null || !reg.valid(localPlayer)) return;
    if(!reg.all_of<PlayerTag,Velocity,Health,Weapon>(localPlayer)) return;

    auto& player = reg.get<PlayerTag>(localPlayer);
    auto& speed  = reg.get<Velocity>(localPlayer);
    auto& health = reg.get<Health>(localPlayer);
    auto& weapon = reg.get<Weapon>(localPlayer);

    switch (t)
    {
    case UpgradeType::health:
        health.maxHealth += 20;
        health.currentHealth = health.maxHealth;
        break;
    case UpgradeType::moveSpeed:
        speed.moveSpeed += 200;
        break;
    case UpgradeType::fire:
        weapon.cooldown -= 0.1f;
        weapon.cooldown = std::max(0.0f, weapon.cooldown);
        break;
    case UpgradeType::damage:
        weapon.damage += 50;
        break;
    }
    player.currentLevel += 1;
    player.currentExp   -= player.expToNext;
    player.expToNext     = player.currentLevel * 5;
}

