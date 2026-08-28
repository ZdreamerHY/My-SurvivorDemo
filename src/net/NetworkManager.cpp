#include "net/NetworkManager.hpp"
#include <iostream>




/*设为非阻塞*/
static void setNonBlocking(SOCKET &s)
{
    u_long mode=1;
    ioctlsocket(s,FIONBIO,&mode);           
}


/*创建服务器*/
bool NetworkManager::startServer(uint16_t port)
{
    m_role=NetRole::Host;
    WSADATA wsa; WSAStartup(MAKEWORD(2,2),&wsa);
    m_sock=socket(AF_INET,SOCK_DGRAM,0);
    sockaddr_in addr;
    addr.sin_family=AF_INET;
    addr.sin_port=htons(port);
    addr.sin_addr.s_addr=INADDR_ANY;
    bind(m_sock,(sockaddr*)& addr,sizeof(addr));
    setNonBlocking(m_sock);
    std::cout << "[net] host UDP socket bound on " << port << "\n";
    return true;
}


/*创建客户端*/
bool NetworkManager::startClient(const char* ip,uint16_t port)
{
    m_role=NetRole::Client;
    WSADATA wsa; WSAStartup(MAKEWORD(2,2),&wsa);
    m_sock=socket(AF_INET,SOCK_DGRAM,0);
    m_peerAddr.sin_family=AF_INET;
    m_peerAddr.sin_port=htons(port);
    inet_pton(AF_INET,ip,&m_peerAddr.sin_addr);
    setNonBlocking(m_sock);
    m_connected=true;


    //发包告知服务器自己的地址
    uint8_t join=JOIN_MAGIC;
    sendto(m_sock,(char*)&join,sizeof(join),0,(sockaddr*)&m_peerAddr,sizeof(m_peerAddr));
    std::cout << "[net] client ready, sent join to " << ip << ":" << port << "\n";
    return true;
}


/*每帧要进行一些确认*/
void NetworkManager::poll()
{
    if(m_role==NetRole::Host)
    {
        uint8_t buf[64];
        sockaddr_in from{};
        int fromLen=sizeof(from);

        int n=recvfrom(m_sock,(char*) &buf,sizeof(buf),0,(sockaddr*) &from,&fromLen);
        if(buf[0]==JOIN_MAGIC && !m_hasPeer)
        {
            m_hasPeer=true;
            m_connected=true;
            m_peerAddr=from;
            std::cout << "[net] host learned client address\n";
        }
        else if(buf[0]==INPUT_MAGIC && n>=(int)sizeof(InputMsg) )
        {
            m_lastInput = *(InputMsg*)&buf[0];
            m_gotInput  = true;
        }

        return ;
    }


    if(m_role==NetRole::Client&&m_connected)
    {
        EntityState buf[4096];
        sockaddr_in from{};
        int fromLen=sizeof(from);
        int n=recvfrom(m_sock,(char*) &buf,sizeof(buf),0,(sockaddr*) &from,&fromLen);
        if (n > 0) {
            int count=n/(int)sizeof(EntityState);
            m_latest.assign(buf,buf+count);
        }


    }
}


/*服务端发送状态*/
void NetworkManager::sentStates(const std::vector<EntityState> &states)
{
    if(m_role!=NetRole::Host||m_hasPeer==false||states.empty()) return;
    sendto(m_sock,(char*) states.data(),(int)(states.size()*sizeof(EntityState)),0,(sockaddr*) &m_peerAddr,sizeof(m_peerAddr));
}


void NetworkManager::shutdown() {
    if (m_sock != INVALID_SOCKET) closesocket(m_sock);
    WSACleanup();
}


void NetworkManager::sendInput(const InputMsg& msg)
{
    if(m_role!=NetRole::Client || !m_connected) return;
    sendto(m_sock,(char*)&msg,sizeof(InputMsg),0,(sockaddr*)&m_peerAddr,sizeof(m_peerAddr));
}
