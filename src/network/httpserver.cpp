#include "httpserver.h"
#include "../data/data.h"
#include <iostream>
#include <sstream>
#include <fstream>
#include <algorithm>
using namespace std;

// ===================== HttpServer =====================

HttpServer::HttpServer() : listenSocket(INVALID_SOCKET), port(0), running(false), hThread(NULL) {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
}

HttpServer::~HttpServer() {
    stop();
    WSACleanup();
}

void HttpServer::route(const string& method, const string& path, RequestHandler handler) {
    routes.push_back({ method, path });
    handlers.push_back(handler);
}

bool HttpServer::start(int p) {
    if (running) return false;
    port = p;

    listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSocket == INVALID_SOCKET) return false;

    int opt = 1;
    setsockopt(listenSocket, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));

    sockaddr_in addr = {};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (::bind(listenSocket, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "[HTTP] 绑定端口 " << port << " 失败！" << endl;
        closesocket(listenSocket);
        return false;
    }

    if (listen(listenSocket, 5) == SOCKET_ERROR) {
        closesocket(listenSocket);
        return false;
    }

    running = true;
    hThread = CreateThread(NULL, 0, serverThread, this, 0, NULL);
    cout << "[HTTP] 服务器已启动: http://localhost:" << port << endl;
    cout << "[HTTP] 请在浏览器中打开上述地址使用 Web 管理界面" << endl;
    return true;
}

void HttpServer::stop() {
    running = false;
    if (listenSocket != INVALID_SOCKET) {
        closesocket(listenSocket);
        listenSocket = INVALID_SOCKET;
    }
    if (hThread) {
        WaitForSingleObject(hThread, 3000);
        CloseHandle(hThread);
        hThread = NULL;
    }
}

DWORD WINAPI HttpServer::serverThread(LPVOID lpParam) {
    HttpServer* self = (HttpServer*)lpParam;
    while (self->running) {
        fd_set readSet;
        FD_ZERO(&readSet);
        FD_SET(self->listenSocket, &readSet);
        timeval timeout = { 1, 0 };
        if (select(0, &readSet, NULL, NULL, &timeout) <= 0) continue;

        sockaddr_in clientAddr = {};
        int addrLen = sizeof(clientAddr);
        SOCKET clientSock = accept(self->listenSocket, (sockaddr*)&clientAddr, &addrLen);
        if (clientSock == INVALID_SOCKET) continue;

        // 为每个客户端创建独立线程
        ClientCtx* ctx = new ClientCtx{ self, clientSock };
        HANDLE hClient = CreateThread(NULL, 0, clientThread, ctx, 0, NULL);
        if (hClient) CloseHandle(hClient);
        else { delete ctx; closesocket(clientSock); }
    }
    return 0;
}

// 客户端处理线程
DWORD WINAPI HttpServer::clientThread(LPVOID lpParam) {
    ClientCtx* ctx = (ClientCtx*)lpParam;
    HttpServer* self = ctx->self;
    SOCKET clientSock = ctx->sock;
    delete ctx;

    self->handleRequest(clientSock);
    return 0;
}

void HttpServer::handleRequest(SOCKET clientSock) {
    char buf[8192];
    int len = ::recv(clientSock, buf, sizeof(buf) - 1, 0);
    if (len > 0) {
        buf[len] = '\0';
        string request(buf);
        string response = processRequest(request);
        int totalSent = 0, remaining = (int)response.size();
        while (totalSent < remaining) {
            int sent = ::send(clientSock, response.c_str() + totalSent, remaining - totalSent, 0);
            if (sent <= 0) break;
            totalSent += sent;
        }
    }
    closesocket(clientSock);
}

string HttpServer::processRequest(const string& request) {
    // 解析 HTTP 请求行: GET /path HTTP/1.1
    istringstream iss(request);
    string method, path, version;
    iss >> method >> path >> version;

    // 提取查询参数
    string queryString;
    size_t qpos = path.find('?');
    if (qpos != string::npos) {
        queryString = path.substr(qpos + 1);
        path = path.substr(0, qpos);
    }

    // 解码查询参数为 key=value 对
    auto getQueryParam = [&](const string& key) -> string {
        size_t start = queryString.find(key + "=");
        if (start == string::npos) return "";
        start += key.size() + 1;
        size_t end = queryString.find('&', start);
        string val = queryString.substr(start, end - start);
        // URL 解码
        string decoded;
        for (size_t i = 0; i < val.size(); i++) {
            if (val[i] == '%' && i + 2 < val.size()) {
                char hex[3] = { val[i + 1], val[i + 2], 0 };
                decoded += (char)strtol(hex, NULL, 16);
                i += 2;
            } else if (val[i] == '+') {
                decoded += ' ';
            } else {
                decoded += val[i];
            }
        }
        return decoded;
    };

    // 静态文件服务：根路径返回 index.html
    if (method == "GET" && path == "/") {
        // 获取 exe 所在目录，自动定位 web 文件夹
        static string baseDir = []() -> string {
            char exePath[MAX_PATH];
            GetModuleFileNameA(NULL, exePath, MAX_PATH);
            string dir(exePath);
            size_t pos = dir.find_last_of("\\/");
            dir = dir.substr(0, pos);
            // exe 在 build/ 下，web 在项目根目录
            ifstream test(dir + "/../web/index.html");
            if (test.good()) return dir + "/../";
            // exe 直接在项目根目录
            ifstream test2(dir + "/web/index.html");
            if (test2.good()) return dir + "/";
            return "./";
        }();
        string html;
        ifstream ifs(baseDir + "web/index.html", ios::binary);
        if (!ifs.is_open()) {
            string body = "<h1>404 - web/index.html not found</h1>";
            stringstream resp;
            resp << "HTTP/1.1 404 Not Found\r\n"
                 << "Content-Type: text/html; charset=utf-8\r\n"
                 << "Access-Control-Allow-Origin: *\r\n"
                 << "Content-Length: " << body.size() << "\r\n"
                 << "Connection: close\r\n\r\n"
                 << body;
            return resp.str();
        }
        // 读取整个文件
        ifs.seekg(0, ios::end);
        size_t fileSize = (size_t)ifs.tellg();
        ifs.seekg(0, ios::beg);
        html.resize(fileSize);
        ifs.read(&html[0], fileSize);
        stringstream resp;
        resp << "HTTP/1.1 200 OK\r\n"
             << "Content-Type: text/html; charset=utf-8\r\n"
             << "Access-Control-Allow-Origin: *\r\n"
             << "Content-Length: " << html.size() << "\r\n"
             << "Connection: close\r\n\r\n"
             << html;
        return resp.str();
    }

    // 处理 /favicon.ico 等非 API 请求
    if (path == "/favicon.ico") {
        string body = "";
        stringstream resp;
        resp << "HTTP/1.1 204 No Content\r\n"
             << "Access-Control-Allow-Origin: *\r\n"
             << "Connection: close\r\n\r\n";
        return resp.str();
    }

    // 匹配路由
    for (size_t i = 0; i < routes.size(); i++) {
        if (method == routes[i].first && path == routes[i].second) {
            // 将查询参数传给 handler
            string body = "";
            if (method == "POST") {
                size_t bpos = request.find("\r\n\r\n");
                if (bpos != string::npos) {
                    body = request.substr(bpos + 4);
                }
            }
            // 处理请求: handler 接收 queryString + "|" + body 作为参数
            string input = queryString + "|" + body;
            string result = handlers[i](input);

            stringstream resp;
            resp << "HTTP/1.1 200 OK\r\n"
                 << "Content-Type: application/json; charset=utf-8\r\n"
                 << "Access-Control-Allow-Origin: *\r\n"
                 << "Content-Length: " << result.size() << "\r\n"
                 << "Connection: close\r\n\r\n"
                 << result;
            return resp.str();
        }
    }

    // 404
    string errBody = JSON::error("Not Found: " + method + " " + path);
    stringstream resp404;
    resp404 << "HTTP/1.1 404 Not Found\r\n"
            << "Content-Type: application/json; charset=utf-8\r\n"
            << "Access-Control-Allow-Origin: *\r\n"
            << "Content-Length: " << errBody.size() << "\r\n"
            << "Connection: close\r\n\r\n"
            << errBody;
    return resp404.str();
}

// ===================== JSON 辅助 =====================
string JSON::encode(const string& s) {
    string out;
    out.reserve(s.size() + 2);
    for (char c : s) {
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default: out += c;
        }
    }
    return out;
}

string JSON::response(const string& body, int code) {
    return body;  // 头部已由调用者添加
}

string JSON::error(const string& msg, int code) {
    return "{\"error\":true,\"message\":\"" + encode(msg) + "\"}";
}

string JSON::ok(const string& data) {
    return "{\"error\":false,\"data\":" + data + "}";
}
