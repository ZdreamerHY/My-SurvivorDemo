#include <SFML/Graphics.hpp>
#include <entt/entt.hpp>
#include "components/Components.hpp"
#include <utils\TextureCache.hpp>
#include <iostream>
#include <systems/EnemyAISystem.hpp>
#include <systems/EnemySpawnSystem.hpp>
#include "systems/MovementSystem.hpp"
#include "systems/PlayerInputSystem.hpp"
#include <systems/CollisionSystem.hpp>
#include <systems/UISystem.hpp>
#include <systems/CombatSystem.hpp>
#include <systems/LifeTimeSystem.hpp>
#include <systems/LevelUpSystem.hpp>
#include <utils/SpatialGrid.hpp>
#include <net/NetworkManager.hpp>
#include <utils/EntityPool.hpp>

enum GameState {playing,gameOver,levelUp};

class Game
{
private:

    GameState m_state=playing;          //游戏状态
    int killNum=0;                      //杀敌计数器

    sf::RenderWindow window;            //游戏窗口对象
    const float fixedDeltaTime;         //游戏逻辑步长
    sf::Clock gameClock;                //SFML时钟，计算每一帧消耗的时间
    float timeAcculator;                 //时间累加器
    float gameTime;                     //游戏时长

    sf::View m_view;
    sf::Vector2f m_worldSize={4000.0f,4000.0f};

    entt::registry registry;            //ECS世界的创建
    EntityPool m_pool{registry};
    entt::entity playerEntity;          //玩家ID
    sf::Clock m_fpsClock;
    unsigned m_frameCount = 0;
    void warmPools();

    EnemySpawnSystem    m_enemySpawn;    //敌人生成
    EnemyAISystem       m_enemyAI;      //敌人AI
    MovementSystem      m_movement;     //玩家移动
    PlayerInputSystem   m_input;        //玩家输入
    bool                m_mouseWasDown=false;  
    CollisionSystem     m_collision;     //碰撞系统
    UISystem            m_UI;            //UI
    LifeTimeSystem      m_life;          //子弹生命周期
    CombatSystem        m_combat;        //子弹发射
    LevelUpSystem       m_level;         //角色升级         
    AudioManager        m_audio;         //音频
    SpatialGrid m_grid{ sf::Vector2f(4000.f, 4000.f), 200.f };      //网格         

    sf::Texture m_bgTex;                 //背景图材质
    sf::Sprite m_bg;

    NetworkManager m_net;
    std::unordered_map<uint32_t,entt::entity> netIdToEntity;
    uint32_t m_nextNetId=2;
    bool     m_clientSpawned = false;  // 防止重复建
    entt::entity m_remotePlayer = entt::null;  // 记下 client 玩家句柄

    /*处理输入事件*/
    void processEvents();

    /*更新游戏逻辑*/
    void updateGame(float dt);

    /*渲染画面*/
    void render();

    /*玩家角色的创建*/
    entt::entity createPlayer(uint32_t netId);


public:

    /*初始化*/
    Game() ;
    void setCollisionMode(CollisionSystem::Mode mode) { m_collision.setMode(mode); }

    /*游戏主循环 */
    void Run();

    /*游戏重开*/
    void restartGame();

    void enableHost()
    {   
        playerEntity=createPlayer(1);
        m_net.startServer(8888);
        warmPools();
    }
    void enableClient(const char* ip,uint16_t port) 
    {   
        m_net.startClient( ip,port);
        playerEntity=createPlayer(2);
        netIdToEntity[2]=playerEntity;    
    }
    void applyState();
};
