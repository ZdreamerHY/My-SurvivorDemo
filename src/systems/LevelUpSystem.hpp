#pragma once
#include <entt/entt.hpp>
#include <SFML/Graphics.hpp>


enum UpgradeType {fire,moveSpeed,health,damage};

class LevelUpSystem
{

private:   
    std::vector<UpgradeType> m_choices;
    std::vector<sf::FloatRect> m_choiceRects;

public:
    bool update(entt::registry& reg,entt::entity localPlayer);
    void rollUpgradeChoices(sf::RenderWindow& window);
    void applyUpgrade(entt::registry& reg,UpgradeType t,entt::entity localPlayer);
    
    const std::vector<UpgradeType>& choices() const{return m_choices;}
    const std::vector<sf::FloatRect>& choiceRect() const{return m_choiceRects;}


};