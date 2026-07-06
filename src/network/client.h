#pragma once
#define _HAS_STD_BYTE 0
#include <winsock2.h>
#include <ws2tcpip.h>
#include <string>
#include <vector>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

class TcpClient {
public:
    TcpClient();
    ~TcpClient();

    bool connect(const string& serverIP, int port);
    void disconnect();
    bool isConnected() const { return connected; }

    string sendCommand(const string& command);  // 发送命令并接收响应

private:
    SOCKET clientSocket;
    bool connected;
};
