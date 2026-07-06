#include <iostream>
#include <fstream>
#include "include/Library.h"
#include "include/UsersList.h"
#include "include/Administrator.h"
#include "include/NormalUser.h"
#include <Windows.h>
using namespace std;

// 主界面菜单
void Show_Menu()
{
    cout << "————————————————————————————————————————————" << endl;
    cout << "============欢迎使用图书管理系统============" << endl;
    cout << "=================1用户登录==================" << endl;
    cout << "=================2用户注册==================" << endl;
    cout << "=================0狠心离开==================" << endl;
    cout << "————————————————————————————————————————————" << endl;
}

void test01()
{
   
}

int main()
{
    userslist u; // 用户列表
    int choice=0;
    
    do {
        Show_Menu();
        ifstream ifs;
        ifs.open("library_users.txt", ios::in);

        // 第一次运行没有用户文件直接注册
        if (!ifs.is_open())
        {
            cout << "暂无用户，请注册。" << endl;
            u.user_register();
            Show_Menu();
        }
        cin >> choice;
        switch (choice)
        {
        case 1:
            u.user_login();
            break;
        case 2:
            u.user_register();
            break;
        case 0:
            cout << "正在退出……" << endl;
            break;
        default:
            system("cls");
        }
    }while(choice!=0);

    Sleep(3000);

    system("pause");

    return 0;
}
