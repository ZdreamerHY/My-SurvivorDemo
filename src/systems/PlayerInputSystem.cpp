#include <SFML/Graphics.hpp>
#include <entt/entt.hpp>
#include <cmath>
#include "components/Components.hpp"
#include <systems/PlayerInputSystem.hpp>

void PlayerInputSystem::update(entt::registry& registry, float dt, sf::RenderWindow& window, sf::View& v, entt::entity localPlayer)
{       
        if(!window.hasFocus())
        {
            if(localPlayer!=entt::null&&registry.valid(localPlayer)&&registry.all_of<Velocity,InputState>(localPlayer))
            {
                registry.get<Velocity>(localPlayer).direction={0,0};
                auto& it=registry.get<InputState>(localPlayer);
                it.fire=false;
                it.moveDir={0,0};

            }
            return ;
        }





        //移动逻辑
        auto view=registry.view<PlayerTag,Velocity,Weapon,InputState>();
        for(auto [entity,player,vel,weapon,input]:view.each())
        {
            if(entity != localPlayer) continue;
            sf::Vector2f dir(0,0);
            if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) dir.y-=1;
            if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) dir.y+=1;
            if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) dir.x-=1;
            if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) dir.x+=1;

            //归一化
            float length=std::sqrt(dir.x*dir.x+dir.y*dir.y);
            if(length>0) dir/=length;

            //更新
            vel.direction=dir;
            input.moveDir=dir;

            
            //切枪逻辑
            bool qDown=sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Q);
            if(qDown&&!m_qWasDown)
            {
                if(weapon.type==Pistol) weapon.type=Shotgun;
                else if(weapon.type==Shotgun) weapon.type=Pistol;
            }
            m_qWasDown=qDown;
            //同步武器状态
            input.weapon=weapon.type;      
            
            
            //开火逻辑
            if(sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) 
            {
                input.fire=true;
                input.aimTarget=sf::Vector2f(window.mapPixelToCoords(sf::Mouse::getPosition(window),v));
            }
            else
            {
                input.fire=false;
            }
        }  


        


        
            
}
