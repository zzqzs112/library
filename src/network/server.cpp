#define _HAS_STD_BYTE 0
#include <winsock2.h>
#include "server.h"
#include "../data/data.h"
#include <iostream>
#include <sstream>
using namespace std;

TcpServer::TcpServer()
    : listenSocket(INVALID_SOCKET), port(0), running(false), hServerThread(NULL) {
    InitializeCriticalSection(&cs);
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
}

TcpServer::~TcpServer() {
    stop();
    DeleteCriticalSection(&cs);
    WSACleanup();
}

bool TcpServer::start(int p) {
    if (running) return false;
    port = p;

    listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSocket == INVALID_SOCKET) {
        cout << "[服务端] 创建Socket失败！错误码: " << WSAGetLastError() << endl;
        return false;
    }

    // 设置 SO_REUSEADDR
    int opt = 1;
    setsockopt(listenSocket, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));

    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (::bind(listenSocket, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "[服务端] 绑定端口 " << port << " 失败！错误码: " << WSAGetLastError() << endl;
        closesocket(listenSocket);
        return false;
    }

    if (listen(listenSocket, SOMAXCONN) == SOCKET_ERROR) {
        cout << "[服务端] 监听失败！" << endl;
        closesocket(listenSocket);
        return false;
    }

    running = true;
    hServerThread = CreateThread(NULL, 0, serverThread, this, 0, NULL);
    cout << "[服务端] TCP服务器已启动，监听端口: " << port << endl;
    return true;
}

void TcpServer::stop() {
    running = false;
    if (listenSocket != INVALID_SOCKET) {
        closesocket(listenSocket);
        listenSocket = INVALID_SOCKET;
    }
    if (hServerThread) {
        WaitForSingleObject(hServerThread, 3000);
        CloseHandle(hServerThread);
        hServerThread = NULL;
    }
    EnterCriticalSection(&cs);
    for (auto h : clientThreads) {
        TerminateThread(h, 0);
        CloseHandle(h);
    }
    clientThreads.clear();
    LeaveCriticalSection(&cs);
    cout << "[服务端] 服务器已停止。" << endl;
}

DWORD WINAPI TcpServer::serverThread(LPVOID lpParam) {
    TcpServer* self = (TcpServer*)lpParam;
    self->acceptLoop();
    return 0;
}

void TcpServer::acceptLoop() {
    while (running) {
        sockaddr_in clientAddr = {};
        int addrLen = sizeof(clientAddr);

        // 设置超时以响应 stop()
        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET(listenSocket, &readSet);
        timeval timeout = { 1, 0 };  // 1秒超时
        int selectResult = select(0, &readSet, NULL, NULL, &timeout);

        if (selectResult <= 0 || !running) continue;

        SOCKET clientSock = accept(listenSocket, (sockaddr*)&clientAddr, &addrLen);
        if (clientSock == INVALID_SOCKET) {
            if (running) cout << "[服务端] 接受连接失败！" << endl;
            continue;
        }

        char ipStr[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &clientAddr.sin_addr, ipStr, sizeof(ipStr));
        cout << "[服务端] 新客户端连接: " << ipStr << ":" << ntohs(clientAddr.sin_port) << endl;

        HANDLE hClient = CreateThread(NULL, 0, clientThread, (LPVOID)(uintptr_t)clientSock, 0, NULL);
        EnterCriticalSection(&cs);
        clientThreads.push_back(hClient);
        LeaveCriticalSection(&cs);
    }
}

DWORD WINAPI TcpServer::clientThread(LPVOID lpParam) {
    SOCKET clientSock = (SOCKET)(uintptr_t)lpParam;
    TcpServer* self = NULL; // 需要访问实例方法，这里简化处理

    char buf[4096];
    string accumulated;

    while (true) {
        int len = recv(clientSock, buf, sizeof(buf) - 1, 0);
        if (len <= 0) break;

        buf[len] = '\0';
        accumulated += buf;

        // 检查是否收到完整命令（以 \n 结尾）
        size_t nlPos = accumulated.find('\n');
        if (nlPos != string::npos) {
            string request = accumulated.substr(0, nlPos);
            accumulated = accumulated.substr(nlPos + 1);

            // 处理命令
            string response;

            // 简单协议：CMD|PARAM1|PARAM2|...
            size_t p1 = request.find('|');
            if (p1 == string::npos) {
                response = "ERROR|Invalid format\n";
            } else {
                string cmd = request.substr(0, p1);
                string params = request.substr(p1 + 1);

                if (cmd == "LOGIN") {
                    size_t p2 = params.find('|');
                    string user = params.substr(0, p2);
                    string pwd = (p2 != string::npos) ? params.substr(p2 + 1) : "";
                    auto users = DataManager::loadUsers();
                    bool ok = false;
                    string role;
                    for (const auto& u : users) {
                        if (u.username == user && u.password == pwd) {
                            ok = true; role = u.role; break;
                        }
                    }
                    response = ok ? ("OK|" + role + "\n") : "ERROR|登录失败\n";
                }
                else if (cmd == "SEARCH") {
                    auto books = DataManager::loadBooks();
                    string result;
                    for (const auto& b : books) {
                        if (b.title.find(params) != string::npos ||
                            b.author.find(params) != string::npos ||
                            b.isbn.find(params) != string::npos) {
                            result += b.title + "|" + b.author + "|" + b.isbn + "|" + b.type + "||";
                        }
                    }
                    response = "OK|" + (result.empty() ? "无结果" : result) + "\n";
                }
                else if (cmd == "LIST") {
                    auto books = DataManager::loadBooks();
                    string result;
                    for (const auto& b : books) {
                        result += b.title + "|" + b.author + "|" + b.isbn + "|" + b.type + "||";
                    }
                    response = "OK|" + result + "\n";
                }
                else if (cmd == "BORROW") {
                    // params: username|isbn
                    size_t p2 = params.find('|');
                    string uname = params.substr(0, p2);
                    string isbn = (p2 != string::npos) ? params.substr(p2 + 1) : "";

                    auto books = DataManager::loadBooks();
                    bool borrowed = false;
                    for (auto& b : books) {
                        if (b.isbn == isbn) {
                            if (b.type == "纸质书" && b.stock > 0) {
                                b.stock--;
                                DataManager::saveBooks(books);
                                BorrowRecord rec = { "borrow", b.title, b.isbn, DateUtil::nowStr(), "否", "NULL", uname };
                                DataManager::appendBorrowRecord(uname, rec);
                                borrowed = true;
                            } else if (b.type == "电子书") {
                                BorrowRecord rec = { "borrow", b.title, b.isbn, DateUtil::nowStr(), "否", "NULL", uname };
                                DataManager::appendBorrowRecord(uname, rec);
                                borrowed = true;
                            }
                            break;
                        }
                    }
                    response = borrowed ? "OK|借阅成功\n" : "ERROR|借阅失败\n";
                }
                else if (cmd == "RETURN") {
                    size_t p2 = params.find('|');
                    string uname = params.substr(0, p2);
                    string isbn = (p2 != string::npos) ? params.substr(p2 + 1) : "";

                    auto records = DataManager::loadBorrowRecords(uname);
                    bool returned = false;
                    for (auto& r : records) {
                        if (r.isbn == isbn && r.isReturned == "否") {
                            r.isReturned = "是";
                            r.returnTime = DateUtil::nowStr();
                            returned = true;
                            break;
                        }
                    }
                    if (returned) {
                        DataManager::saveBorrowRecords(uname, records);
                        auto books = DataManager::loadBooks();
                        for (auto& b : books) {
                            if (b.isbn == isbn && b.type == "纸质书") { b.stock++; break; }
                        }
                        DataManager::saveBooks(books);
                    }
                    response = returned ? "OK|归还成功\n" : "ERROR|归还失败\n";
                }
                else if (cmd == "HISTORY") {
                    auto records = DataManager::loadBorrowRecords(params);
                    string result;
                    for (const auto& r : records) {
                        result += r.bookName + "|" + r.isbn + "|" + r.borrowTime + "|" + r.isReturned + "||";
                    }
                    response = "OK|" + result + "\n";
                }
                else {
                    response = "ERROR|未知命令: " + cmd + "\n";
                }
            }

            ::send(clientSock, response.c_str(), (int)response.size(), 0);
        }
    }

    closesocket(clientSock);
    return 0;
}

string TcpServer::processCommand(const string& request) {
    // 预留扩展接口
    return "ERROR|Not implemented";
}
