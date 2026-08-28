#pragma once
#include <SFML/Audio.hpp>

class AudioManager
{
private:
    sf::SoundBuffer fireBuf;
    sf::SoundBuffer enemyDieBuf;
    sf::SoundBuffer playerDieBuf;

    std::optional<sf::Sound> playerDie;
    std::optional<sf::Sound> fire;
    std::optional<sf::Sound> enemyDie;
    
    

public:
    void load()
    {
        fireBuf.loadFromFile("assets/sounds/shoot.wav");
        fire.emplace(fireBuf);

        enemyDieBuf.loadFromFile("assets/sounds/enemyDie.wav");
        enemyDie.emplace(enemyDieBuf);

        playerDieBuf.loadFromFile("assets/sounds/playerDie.wav");
        playerDie.emplace(playerDieBuf);
    }

    void playFire()
    {
        if(fire)
        fire->play();
    }

    void playEnemyDie()
    {
        if(enemyDie)
        enemyDie->play();
    }

    void playPlayerDie()
    {
        if(playerDie)
        playerDie->play();
    }

};