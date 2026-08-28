#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <cstdint>
#include <thread>
#include <chrono>

#pragma pack(push,1)            //结构体按1字节对齐，消除空隙
struct PlayerSnapshot
{
    uint32_t networkId;
    float x;
    float y;
};
#pragma pack(pop)

int main()
{
    WSADATA wsa;
    WSAStartup(MAKEWORD(2,2),&wsa);

    int serverFd=socket(AF_INET,SOCK_STREAM,0);
    sockaddr_in addr;
    addr.sin_family=AF_INET;
    addr.sin_port=htons(8888);
    addr.sin_addr.s_addr=INADDR_ANY;
    bind(serverFd,(sockaddr*)&addr,sizeof(addr));
    listen(serverFd,1);
    std::cout<<"1 \n";

    int clientFd=accept(serverFd,nullptr,nullptr);
    std::cout<<"2 \n";

    PlayerSnapshot s;
    s.networkId=1;
    s.x=0.1;
    s.y=0.1;

    for(int i=0;i<10;i++)
    {
        s.x+=0.1;
        send(clientFd,(char*)&s,sizeof(s),0);
        std::cout << "host: sent netId=" << s.networkId
                  << " x=" << s.x << " y=" << s.y << "\n";
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
    }

    closesocket(clientFd);
    closesocket(serverFd);
    WSACleanup();
    return 0;
    
}