#pragma once
#define _HAS_STD_BYTE 0
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <string>
#include <vector>
#include <functional>
#include <map>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

// HTTP 服务器 — 为 Web GUI 提供 REST API + 静态文件服务
class HttpServer {
public:
    HttpServer();
    ~HttpServer();

    bool start(int port = 8080);
    void stop();
    bool isRunning() const { return running; }
    int getPort() const { return port; }

    // 注册路由: GET|POST /path -> handler(request) -> response
    using RequestHandler = function<string(const string&)>;
    void route(const string& method, const string& path, RequestHandler handler);

private:
    static DWORD WINAPI serverThread(LPVOID lpParam);
    static DWORD WINAPI clientThread(LPVOID lpParam);
    void handleRequest(SOCKET clientSock);
    string processRequest(const string& request);

    struct ClientCtx { HttpServer* self; SOCKET sock; };

    SOCKET listenSocket;
    int port;
    volatile bool running;
    HANDLE hThread;
    vector<pair<string, string>> routes;       // method|path pairs
    vector<RequestHandler> handlers;           // corresponding handlers
};

// JSON 辅助函数
namespace JSON {
    string encode(const string& s);           // JSON 字符串转义
    string response(const string& body, int code = 200);
    string error(const string& msg, int code = 400);
    string ok(const string& data = "{}");
}
