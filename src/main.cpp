#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _HAS_STD_BYTE 0
#include <iostream>
#include <fstream>
#include <string>
#include <windows.h>
#include "include/common.h"
#include "data/data.h"
#include "business/system.h"
#include "ui/Admin.h"
#include "ui/User.h"
#include "network/httpserver.h"
#include "network/api_routes.h"
using namespace std;

// 全局实例
OverdueManager* g_overdueMgr = nullptr;
HttpServer* g_httpServer = nullptr;

void ShowMainMenu() {
    system("cls");
    cout << endl;
    cout << "╔══════════════════════════════════════════╗" << endl;
    cout << "║        📚 图书管理系统 v2.0              ║" << endl;
    cout << "║        Library Management System        ║" << endl;
    cout << "╠══════════════════════════════════════════╣" << endl;
    cout << "║        1. 用户登录                       ║" << endl;
    cout << "║        2. 用户注册                       ║" << endl;
    cout << "║        3. 网络客户端模式                  ║" << endl;
    cout << "║        4. 启动 Web 管理界面               ║" << endl;
    if (g_httpServer && g_httpServer->isRunning()) {
        cout << "║             ✅ Web 运行中:                 ║" << endl;
        cout << "║        http://localhost:8080               ║" << endl;
    }
    cout << "║        0. 退出系统                       ║" << endl;
    cout << "╚══════════════════════════════════════════╝" << endl;
    cout << "请选择: ";
}

void UserRegister() {
    system("cls");
    cout << "\n========== 用户注册 ==========" << endl;

    string username, password;
    cout << "请输入用户名: ";
    cin >> username;
    cout << "请输入密码: ";
    cin >> password;

    auto users = DataManager::loadUsers();

    // 检查用户名是否重复
    for (const auto& u : users) {
        if (u.username == username) {
            cout << "用户名已存在！注册失败。" << endl;
            Sleep(2000);
            return;
        }
    }

    // 第一个注册的用户默认为管理员
    string role = users.empty() ? "管理员" : "普通用户";
    users.push_back({ username, password, role });
    DataManager::saveUsers(users);

    cout << "注册成功！您的角色是: " << role << endl;
    if (role == "管理员") {
        cout << "（由于您是第一个注册用户，已被设置为管理员）" << endl;
    }
    Sleep(2000);
}

void UserLogin() {
    system("cls");
    cout << "\n========== 用户登录 ==========" << endl;

    string username, password;
    cout << "用户名: ";
    cin >> username;
    cout << "密码: ";
    cin >> password;

    auto users = DataManager::loadUsers();
    UserInfo* foundUser = nullptr;

    for (auto& u : users) {
        if (u.username == username && u.password == password) {
            foundUser = &u;
            break;
        }
    }

    if (!foundUser) {
        cout << "用户名或密码错误！" << endl;
        Sleep(2000);
        return;
    }

    cout << "登录成功！欢迎 " << foundUser->username
         << " (" << foundUser->role << ")" << endl;
    Sleep(1000);

    if (foundUser->role == "管理员") {
        AdminUI adminUI(*foundUser);
        adminUI.show();
    } else {
        UserUI userUI(*foundUser);
        userUI.show();
    }
}

void NetworkClientMode() {
    system("cls");
    cout << "\n========== 网络客户端模式 ==========" << endl;

    string serverIP;
    int port;
    cout << "服务器IP (默认 127.0.0.1): ";
    getline(cin, serverIP);
    if (serverIP.empty()) serverIP = "127.0.0.1";

    cout << "端口 (默认 " << NETWORK_PORT << "): ";
    string portStr;
    getline(cin, portStr);
    port = portStr.empty() ? NETWORK_PORT : stoi(portStr);

    // TcpClient 实现在 network/client.cpp 中
    // 此处提供简单的命令行交互
    cout << "\n正在连接 " << serverIP << ":" << port << " ……" << endl;

    // 需要包含 network/client.h
    // TcpClient client;
    // if (!client.connect(serverIP, port)) { ... }

    cout << "网络客户端功能需要编译 network/client.cpp。" << endl;
    cout << "请确保在项目中包含所有源文件。" << endl;
    Sleep(2000);
}

int main() {
    // 设置控制台编码为 UTF-8
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    // 设置控制台标题
    SetConsoleTitleA("图书管理系统 v2.0 - Library Management System");

    // 确保数据目录存在
    CreateDirectoryA("runtime", NULL);
    CreateDirectoryA("runtime\\backup", NULL);

    // 初始化数据文件（如果不存在）
    if (!DataManager::fileExists("runtime/library_users.txt")) {
        ofstream ofs("runtime/library_users.txt");
        ofs.close();
    }
    if (!DataManager::fileExists("runtime/my_library.txt")) {
        ofstream ofs("runtime/my_library.txt");
        ofs.close();
    }

    // 启动逾期检测后台线程
    g_overdueMgr = new OverdueManager();
    g_overdueMgr->start();

    // 初始化并自动启动 HTTP 服务器（Web 管理界面）
    g_httpServer = new HttpServer();
    setupApiRoutes(*g_httpServer);
    g_httpServer->start(8080);

    int choice;
    do {
        ShowMainMenu();
        cin >> choice;
        cin.ignore(10000, '\n');

        switch (choice) {
        case 1:
            UserLogin();
            break;
        case 2:
            UserRegister();
            break;
        case 3:
            NetworkClientMode();
            break;
        case 4:
            if (g_httpServer && !g_httpServer->isRunning()) {
                g_httpServer->start(8080);
                cout << "\n[提示] 请在浏览器中打开 http://localhost:8080 访问 Web 管理界面" << endl;
                cout << "按任意键返回主菜单……" << endl;
                cin.get();
            } else {
                cout << "Web 服务器已在运行中！访问 http://localhost:8080" << endl;
                Sleep(2000);
            }
            break;
        case 0:
            cout << "\n正在退出系统……" << endl;
            break;
        default:
            cout << "无效选择！" << endl;
            Sleep(1000);
        }
    } while (choice != 0);

    // 清理
    if (g_overdueMgr) {
        g_overdueMgr->stop();
        delete g_overdueMgr;
    }
    if (g_httpServer) {
        g_httpServer->stop();
        delete g_httpServer;
    }

    cout << "感谢使用图书管理系统，再见！" << endl;
    Sleep(1500);

    return 0;
}
