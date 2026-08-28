#define _WIN32_WINNT 0x0600
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iostream>
#include <cstdint>
#include <thread>
#include <chrono>


#pragma pack(push,1)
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

    int sock=socket(AF_INET,SOCK_STREAM,0);
    sockaddr_in addr;
    addr.sin_family=AF_INET;
    addr.sin_port=htons(8888);
    inet_pton(AF_INET,"127.0.0.1",&addr.sin_addr);

    connect(sock,(sockaddr*)&addr,sizeof(addr));
    std::cout << "client: connected to host\n";

    PlayerSnapshot s;
    for(int i=0;i<10;i++)
    {
        int n=recv(sock,(char*)&s,sizeof(s),0);
        std::cout << "client: got  netId=" << s.networkId
                  << " x=" << s.x << " y=" << s.y << "\n";
    }

    closesocket(sock); WSACleanup();
    return 0;
}

