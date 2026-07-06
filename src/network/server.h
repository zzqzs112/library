#pragma once
#define _HAS_STD_BYTE 0
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <string>
#include <vector>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

// 命令处理器类型
typedef string (*CommandHandler)(const string& params);

class TcpServer {
public:
    TcpServer();
    ~TcpServer();

    bool start(int port);
    void stop();
    bool isRunning() const { return running; }
    int getPort() const { return port; }

private:
    static DWORD WINAPI serverThread(LPVOID lpParam);
    static DWORD WINAPI clientThread(LPVOID lpParam);
    void acceptLoop();
    string processCommand(const string& request);

    SOCKET listenSocket;
    int port;
    volatile bool running;
    HANDLE hServerThread;
    vector<HANDLE> clientThreads;
    CRITICAL_SECTION cs;
};
