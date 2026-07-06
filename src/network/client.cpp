#define _HAS_STD_BYTE 0
#include <winsock2.h>
#include "client.h"
#include <iostream>
using namespace std;

TcpClient::TcpClient() : clientSocket(INVALID_SOCKET), connected(false) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
}

TcpClient::~TcpClient() {
    disconnect();
    WSACleanup();
}

bool TcpClient::connect(const string& serverIP, int port) {
    if (connected) return true;

    clientSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (clientSocket == INVALID_SOCKET) {
        cout << "[客户端] 创建Socket失败！" << endl;
        return false;
    }

    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    inet_pton(AF_INET, serverIP.c_str(), &addr.sin_addr);

    if (::connect(clientSocket, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "[客户端] 连接服务器 " << serverIP << ":" << port << " 失败！" << endl;
        closesocket(clientSocket);
        clientSocket = INVALID_SOCKET;
        return false;
    }

    connected = true;
    cout << "[客户端] 已连接到 " << serverIP << ":" << port << endl;
    return true;
}

void TcpClient::disconnect() {
    if (clientSocket != INVALID_SOCKET) {
        closesocket(clientSocket);
        clientSocket = INVALID_SOCKET;
    }
    connected = false;
}

string TcpClient::sendCommand(const string& command) {
    if (!connected) {
        return "ERROR|未连接到服务器";
    }

    // 发送命令（添加换行符作为终止符）
    string cmd = command + "\n";
    int sent = ::send(clientSocket, cmd.c_str(), (int)cmd.size(), 0);
    if (sent <= 0) {
        connected = false;
        return "ERROR|发送失败";
    }

    // 接收响应
    char buf[4096];
    int recvLen = recv(clientSocket, buf, sizeof(buf) - 1, 0);
    if (recvLen <= 0) {
        connected = false;
        return "ERROR|接收失败";
    }

    buf[recvLen] = '\0';
    string response(buf);

    // 去除末尾换行符
    if (!response.empty() && response.back() == '\n')
        response.pop_back();

    return response;
}
