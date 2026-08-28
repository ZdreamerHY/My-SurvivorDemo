#include <SFML/Graphics.hpp>
#include <systems/UISystem.hpp>
#include <entt/entt.hpp>
#include <components/Components.hpp>

UISystem::UISystem()
    : T_health(font, "HP: 100", 24),     
      T_gameTime(font, "Time: 0", 24),
      T_gameOver(font,"111",24),
      T_result(font,"111",24),
      T_option(font,"111",24),
      T_levelTitle(font,"111",24)
{
    fontLoaded=font.openFromFile("D:/SurvivorDemo/assets/fonts/arial.ttf");
    T_health.setFont(font);
    T_health.setPosition({20.0f,20.0f});
    T_health.setFillColor(sf::Color::Green);
    T_health.setCharacterSize(24);

    T_gameTime.setFont(font);
    T_gameTime.setPosition({20.0f,50.0f});
    T_gameTime.setFillColor(sf::Color::Green);
    T_gameTime.setCharacterSize(24);

    T_result.setFont(font);
    T_result.setFillColor(sf::Color::Green);
    T_result.setCharacterSize(24);


    T_levelTitle.setFont(font);
    T_levelTitle.setCharacterSize(28);
    T_levelTitle.setFillColor(sf::Color::Yellow);

    T_option.setFont(font);
    T_option.setCharacterSize(28);
    T_option.setFillColor(sf::Color::White);

}

void UISystem::draw(entt::registry& reg,sf::RenderWindow& window,float time)
{
    if (!fontLoaded) return;
    auto playerView=reg.view<PlayerTag,Health>();
    for(auto [entity,player,playerHealth]:playerView.each())
    {
        T_health.setString("HP:"+std::to_string(playerHealth.currentHealth)+"/"+std::to_string(playerHealth.maxHealth));
        T_gameTime.setString("Time"+std::to_string(static_cast<int>(time))+"s"+"\n"   + "Level: "+std::to_string(player.currentLevel));
    }
    window.draw(T_health);
    window.draw(T_gameTime);
}

void UISystem::drawGameOver(sf::RenderWindow& window,int time,int killNum)
{
    if(!fontLoaded) return;
    sf::Vector2u size=window.getSize();
    T_result.setString( "Survived: "+std::to_string(time) +"s\n"
                        "Kill: "+std::to_string(killNum)+"\n"
                        "Preass R to restart");
    T_result.setPosition({size.x/2,size.y/2});
    window.draw(T_result);
}


void UISystem::drawLevelUp(sf::RenderWindow& window,
        const std::vector<UpgradeType>& choices,
        const std::vector<sf::FloatRect>& rects)
{
    if (!fontLoaded) return;
    static const char* names[] = {"1.Fire Rate", "2.Move Speed", "3.Max Health", "4.Damage"};

    T_levelTitle.setString("LEVEL UP!  Pick one ");
    T_levelTitle.setPosition({window.getSize().x / 2.f - 160, rects[0].position.y - 50});
    window.draw(T_levelTitle);

    for (size_t i = 0; i < choices.size(); ++i) {
        sf::RectangleShape box(rects[i].size);
        box.setPosition(rects[i].position);
        box.setFillColor(sf::Color(40, 40, 60, 220));
        window.draw(box);

        T_option.setString(names[(int)choices[i]]);
        T_option.setPosition(rects[i].position + sf::Vector2f(20, 20));
        window.draw(T_option);
    }
}