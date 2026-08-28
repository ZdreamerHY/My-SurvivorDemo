#pragma once
#include <SFML/Graphics.hpp>
#include <entt/entt.hpp>
#include <systems/LevelUpSystem.hpp>

class UISystem
{

private:
    sf::Font font;
    sf::Text T_health;
    sf::Text T_gameTime;
    sf::Text T_result;
    sf::Text T_gameOver;
    sf::Text T_levelTitle;   
    sf::Text T_option;       
    bool fontLoaded =false;
public:
    UISystem();
    void draw(entt::registry& reg,sf::RenderWindow& window,float time);
    void drawGameOver(sf::RenderWindow& window,int time,int killNums);
    void drawLevelUp(sf::RenderWindow& window,
                     const std::vector<UpgradeType>& choices,
                     const std::vector<sf::FloatRect>& rects); 
};


