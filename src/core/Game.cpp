#include <SFML/Graphics.hpp>
#include <entt/entt.hpp>
#include "components/Components.hpp"
#include "systems/MovementSystem.hpp"
#include "systems/PlayerInputSystem.hpp"
#include <utils\TextureCache.hpp>
#include <iostream>
#include <core/Game.hpp>
#include <systems/UISystem.hpp>
#include <filesystem>




    /*处理输入事件*/
    void Game::processEvents()
    {
        while(const auto event=window.pollEvent())
        {
            if(event->is<sf::Event::Closed>())
            {
                window.close();
            }
        }


        if(m_state==gameOver)
        {
            if(sf::Keyboard::isKeyPressed(sf::Keyboard::Key::R))
            {
                restartGame();
            }
        }


        bool down = sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
        if(m_state==levelUp && down && !m_mouseWasDown)
        {
            sf::Vector2f mousePos = sf::Vector2f(sf::Mouse::getPosition(window));
            for(int i=0;i<3;i++)
            {
                if(m_level.choiceRect()[i].contains(mousePos))
                {
                    m_level.applyUpgrade(registry,  m_level.choices()[i],playerEntity);
                    m_state = playing;
                    break;
                }
            }
        }
        m_mouseWasDown = down;   // 更新状态，松开后才能再次触发
    }              


    /*更新游戏逻辑*/
    void Game::updateGame(float dt)
    {

        m_net.poll();
        // host 检测到 client 刚连上，就给它造一个玩家实体
        if(m_net.role()==NetRole::Host && m_net.m_hasPeer && !m_clientSpawned)
        {
            m_remotePlayer = createPlayer(m_nextNetId++);  
            m_clientSpawned = true;
        }
        if(m_net.role()==NetRole::Client)
        {
            // 让镜头跟随本机玩家，保证下面 aimTarget 计算用的 m_view 正确
            if(playerEntity!=entt::null && registry.valid(playerEntity) && registry.all_of<Transform>(playerEntity))
            {
                float a=m_view.getSize().x/2, b=m_view.getSize().y/2;
                sf::Vector2f pos=registry.get<Transform>(playerEntity).position;
                pos.x=std::clamp(pos.x,a,m_worldSize.x-a);
                pos.y=std::clamp(pos.y,b,m_worldSize.y-b);
                m_view.setCenter(pos);
            }


            //采集客户端玩家输入状态
            m_input.update(registry,dt,window,m_view,playerEntity);

            //消除输入到显示的延迟，先在本地运行输入
            m_movement.update(registry,dt);

            //状态打包上传给服务端
            if(playerEntity!=entt::null)
            {
                auto &input=registry.get<InputState>(playerEntity);
                InputMsg msg{};
                msg.moveX=input.moveDir.x;
                msg.moveY=input.moveDir.y;
                msg.aimX=input.aimTarget.x;
                msg.aimY=input.aimTarget.y;
                msg.fire   = input.fire ? 1 : 0;
                msg.weapon=input.weapon;
                m_net.sendInput(msg);
            }
            

            applyState();
        }
        else
        {
            if(m_net.role()==NetRole::Host && m_net.hasInput() && m_remotePlayer!=entt::null)
            {
                const InputMsg& m = m_net.lastInput();
                auto& vel   = registry.get<Velocity>(m_remotePlayer);
                auto& input = registry.get<InputState>(m_remotePlayer);
                vel.direction = sf::Vector2f(m.moveX, m.moveY);    
                input.moveDir  = vel.direction;
                input.fire     = m.fire != 0;
                input.aimTarget= sf::Vector2f(m.aimX, m.aimY);
                input.weapon   = m.weapon;
                registry.get<Weapon>(m_remotePlayer).type = static_cast<WeaponType>(m.weapon);  
                m_net.clearInput();
            }

            if(m_state!=playing) return;
            m_input.update(registry,dt,window,m_view,playerEntity);
            m_enemySpawn.update(registry,dt,m_pool);
            m_enemyAI.update(registry,dt);
            m_movement.update(registry,dt);

            //角色移动之后更新摄像头
            auto playerView=registry.view<PlayerTag,Transform>();
            if(playerEntity!=entt::null&&registry.valid(playerEntity)&&registry.all_of(playerEntity))
            {   
                float a=m_view.getSize().x/2;
                float b=m_view.getSize().y/2;
                sf::Vector2f pos=registry.get<Transform>(playerEntity).position;
                pos.x=std::clamp(pos.x,a,m_worldSize.x-a);
                pos.y=std::clamp(pos.y,b,m_worldSize.y-b);

                m_view.setCenter(pos);
            }

            m_collision.update(registry,dt,m_life,m_audio,m_grid);
            m_combat.update(registry,dt,m_audio,m_pool);
            m_life.update(registry,dt,m_pool);

            //角色死亡检测
            
            for(auto [entity,player,transform]:playerView.each())
            {
                if(player.isAlive==false)
                {
                    m_state=gameOver;
                    
                }
            }

            //角色升级检测
            if(m_state==playing&&m_level.update(registry,playerEntity))
            {
                m_level.rollUpgradeChoices(window);
                m_state=levelUp;
            }


            //房主发送状态
            if(m_net.role()==NetRole::Host)
            {
                std::vector<EntityState> states;
                auto netView=registry.view<NetworkId,Transform>(entt::exclude<Dormant>);
                for( auto [entity,netId,pos]:netView.each())
                {
                    uint8_t type;
                    if(registry.any_of<PlayerTag>(entity))
                    {
                        type=0;
                    }
                    else if(registry.any_of<EnemyTag>(entity))
                    {
                        type=1;
                    }
                    else if(registry.any_of<Projectile>(entity))
                    {
                        type=2;
                    }

                    states.push_back({netId.id,type,pos.position.x,pos.position.y});
                }
                m_net.sentStates(states);
                
            }
            
        }
        

    }         


    /*渲染画面*/
    void Game::render()
    {
        window.clear(sf::Color(20,20,20));              //每一帧开头用来清空画面的
        window.setView(m_view);                         //世界视图
        window.draw(m_bg);

        registry.view<Transform, Renderable>(entt::exclude<Dormant>).each
        (
            [&](entt::entity e, Transform& t, Renderable& r) 
            {
                r.sprite.setPosition(t.position);
                if(e == playerEntity)                    r.sprite.setColor(sf::Color(120,230,120)); // 本机玩家=绿
                else if(registry.any_of<PlayerTag>(e))   r.sprite.setColor(sf::Color(240,130,90)); // 远程玩家=橙
                else                                     r.sprite.setColor(sf::Color::White);     // 敌人/子弹=原色
                window.draw(r.sprite);
            }
        );

        window.setView(window.getDefaultView());

        if(m_state==playing)
        {
            m_UI.draw(registry,window,gameTime);
        }
        if(m_state==gameOver)
        {
            m_UI.drawGameOver(window, gameTime, m_collision.getKillNum());
        }
        if(m_state==levelUp)
        {
            m_UI.drawLevelUp(window,m_level.choices(),m_level.choiceRect());
        }

        window.display();                               //每一帧结尾必须调用
        ++m_frameCount;
        const float elapsed = m_fpsClock.getElapsedTime().asSeconds();
        if (elapsed >= 1.f) {
            const char* mode = m_collision.mode() == CollisionSystem::Mode::Naive ? "naive"
                             : m_collision.mode() == CollisionSystem::Mode::LegacyGrid ? "legacy" : "grid";
            window.setTitle(std::string("DEMO | ") + mode + " | FPS "
                + std::to_string(static_cast<int>(m_frameCount / elapsed))
                + " | pool reused " + std::to_string(m_pool.stats().reused)
                + " | idle E/B " + std::to_string(m_pool.idle(PoolKind::Enemy))
                + "/" + std::to_string(m_pool.idle(PoolKind::Projectile)));
            m_frameCount = 0;
            m_fpsClock.restart();
        }
    }                     
    

    /*玩家角色的创建*/
    entt::entity Game::createPlayer(uint32_t netId)
    {
        auto player=registry.create();
        registry.emplace<PlayerTag>(player,200.0f,1.0f,true);
        registry.emplace<Transform>(player, m_worldSize/2.0f,m_worldSize/2.0f);
        registry.emplace<Weapon>(player,0.4f,0.0f,50,Pistol);
        registry.emplace<Velocity>(player, sf::Vector2f{0.0f,0.0f},200.0f );
        registry.emplace<Health>(player,10000,10000);
        registry.emplace<Collision>(player,16);

        registry.emplace<InputState>(player);
        registry.emplace<NetworkId>(player,netId);              //本地玩家固定为1


        registry.emplace<Renderable>(player,TextureCache::get("assets/textures/player.png"));
        auto& ps=registry.get<Renderable>(player).sprite;
        sf::FloatRect b=ps.getLocalBounds();
        ps.setOrigin({b.size.x/2,b.size.y/2.0f});
        float target = 48.f;                                     // 想要的角色边长
        ps.setScale({target / b.size.x, target / b.size.y});    // 缩放到目标大小
        return player;
    }


    /*初始化*/
    Game::Game()  : fixedDeltaTime(1.0f/60.0f)  ,  m_bg(m_bgTex)               
    {
        window.create(sf::VideoMode{{1280,720}},"DEMO");
        timeAcculator=0.0f;
        gameTime=0.0f;
        playerEntity=entt::null;

        m_view.setSize(sf::Vector2f(window.getSize()));
        m_view.setCenter(m_worldSize/2.f);

        m_bgTex.loadFromFile("assets/textures/bg.png");
        m_bgTex.setRepeated(true);
        m_bg.setTexture(m_bgTex);
        m_bg.setTextureRect(sf::IntRect({0,0},{4000,4000}));
        

        m_audio.load();
    }


    /*游戏主循环 */
    void Game::Run()
    {
        while(window.isOpen())
        {
            
            //获取上一帧消耗的时间,放入时间蓄水池
            float frameTime=gameClock.restart().asSeconds();
            frameTime=std::min(0.25f,frameTime);
            timeAcculator+=frameTime;

            //只在playing状态下启动计时器
            if(m_state==playing)
            gameTime+=frameTime;
            //处理输入事件
            processEvents();

            //更新游戏逻辑,当蓄水池里的时间大于1/60秒，就执行一次更新
            while(timeAcculator>=fixedDeltaTime)
            {
                updateGame(fixedDeltaTime);
                timeAcculator-=fixedDeltaTime;
            }

            //渲染画面
            render();
        }
    }


    /*游戏重开*/
    void Game::restartGame()
    {
        m_life.reset();
        m_pool.reset();
        m_enemySpawn.reset();
        registry.clear();
        gameTime=0;
        m_collision.setKillNum(0);
        if(m_net.role()!=NetRole::Client)
        {
            playerEntity=createPlayer(1);
            warmPools();
        }
        m_state=playing;
    }

    void Game::warmPools() {
        m_pool.prewarm(PoolKind::Enemy, 128, TextureCache::get("assets/textures/enemy.png"));
        m_pool.prewarm(PoolKind::Projectile, 256, TextureCache::get("assets/textures/ShockWave2.png"));
    }


    /*接收状态运行*/
    void Game::applyState()
    {
        std::unordered_set<uint32_t> seen;
        for( const auto &s : m_net.getLatestState())
        {
            entt::entity e;
            auto a=netIdToEntity.find(s.netId);
            if(a!=netIdToEntity.end())
            {
                e=a->second;
            }
            else
            {
                e=registry.create();
                registry.emplace<Transform>(e,sf::Vector2f(s.x,s.y));
                const char* tex= (s.type==0) ? "assets/textures/player.png"
                                :(s.type==1) ? "assets/textures/enemy.png"
                                :"assets/textures/ShockWave2.png";
                if(s.type==0) registry.emplace<PlayerTag>(e);
                registry.emplace<Renderable>(e,TextureCache::get(tex));
                
                auto &p=registry.get<Renderable>(e).sprite;
                sf::FloatRect b=p.getLocalBounds();
                p.setOrigin({b.size.x/2.0f,b.size.y/2.0f});
                p.setScale({48.0/b.size.x,48.0/b.size.y});

                netIdToEntity[s.netId]=e;

                
            }
            if(e!=playerEntity)
            {
                registry.get<Transform>(e).position = { s.x, s.y };
            }
             
             seen.insert(s.netId);

        }


        for(auto it=netIdToEntity.begin() ;it!=netIdToEntity.end() ;)
        {
            if(seen.find(it->first)==seen.end())
            {
                registry.destroy(it->second);
                it = netIdToEntity.erase(it);         
            }
            else
            {
                it++;
            }
        }
    }


int main(int argc, char** argv) {
    std::cout << "cwd = " << std::filesystem::current_path() << std::endl;
    try {
        Game game;
        for (int i = 1; i < argc; ++i) {
            const std::string arg(argv[i]);
            if (arg == "--collision=naive") game.setCollisionMode(CollisionSystem::Mode::Naive);
            else if (arg == "--collision=legacy") game.setCollisionMode(CollisionSystem::Mode::LegacyGrid);
        }
        if (argc >= 2 && std::string(argv[1]) == "host")
        game.enableHost();
        else if (argc >= 3 && std::string(argv[1]) == "client")
        game.enableClient(argv[2],8888);
        game.Run();
    } catch (const std::exception& e) {
        std::cerr << "崩溃原因: " << e.what() << std::endl;
        system("pause");
        return 1;
    }
}
