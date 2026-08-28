#pragma once
#define _WIN32_WINNT 0x0600
#include <winsock2.h>          // 必须在任何 windows.h / SFML 之前
#include <ws2tcpip.h>
#include <cstdint>
#include <vector>

static constexpr uint8_t INPUT_MAGIC = 0x02;

#pragma pack(push,1)
struct EntityState
{
    uint32_t netId;
    uint8_t type;
    float x;
    float y;
};
#pragma pack(pop);

#pragma pack(push,1)
struct InputMsg {
    uint8_t  type   = INPUT_MAGIC;   // 包首 1 字节，区分 JOIN / INPUT
    float    moveX;
    float    moveY;
    uint8_t  fire;                   // 0 / 1
    float    aimX;
    float    aimY;
    int      weapon;                 // Pistol=0 / Shotgun=1 
};
#pragma pack(pop)




enum NetRole {None,Host,Client};

class NetworkManager
{
public:
    bool startServer(uint16_t  port);
    bool startClient(const char* ip,uint16_t port);
    void poll();
    void sentStates(const std::vector<EntityState> &entityState);
    const std::vector<EntityState>& getLatestState() const {return m_latest;}
    NetRole role() const {return m_role;};
    bool connected() const {return m_connected;}
    void shutdown();
    bool    m_hasPeer = false;                  // host 是否已得知 client 地址



    bool        hasInput()  const { return m_gotInput; }
    const InputMsg& lastInput() const { return m_lastInput; }
    void        clearInput()      { m_gotInput = false; }
    void        sendInput(const InputMsg& msg);   // client 调用

    // 私有成员（m_latest 附近加）：
    InputMsg m_lastInput{};
    bool     m_gotInput = false;


private:
    NetRole m_role = NetRole::None;
    SOCKET  m_sock = INVALID_SOCKET;            
    sockaddr_in m_peerAddr{};                    //对端地址,host 从首包学来，client 启动时已知
    
    bool    m_connected = false;
    std::vector<EntityState> m_latest;
    static constexpr uint8_t JOIN_MAGIC = 0x01; // 客户端上线时发的一个字节

};
