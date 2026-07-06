#include "../include/UsersList.h"
#include "../include/User.h"
#include "../include/Administrator.h"
#include "../include/NormalUser.h"
#include "../include/Library.h"
#include <windows.h>
#include <fstream>
#include <iostream>
using namespace std;

bool userslist::usersIsEmpty()
{
    ifstream ifs("library_users.txt", ios::in);
    if (!ifs.is_open()) return true;

    char ch;
    ifs >> ch;
    if (ifs.eof()) return true;
    return false;
}

bool userslist::userIsfound(string n_name, string n_pwd)
{
    loadUsers();
    for (size_t i = 0; i < users_list.size(); i++)
    {
        if (users_list[i]->getusername() == n_name)
        {
            return true;
        }
    }
    return false;
}

void userslist::user_register()//用户注册
{
    string username, password;

    cout << "请设置用户名(设置后不可修改): ";
    cin >> username;
    cout << "请设置密码: ";
    cin >> password;

    if (userIsfound(username, password))
    {
        cout << "用户名重复！注册失败！请于三秒后重试！" << endl;
        Sleep(3000);
        system("cls");
        return;
    }

    bool isFirstUser = users_list.empty();

    ofstream ofs;
    ofs.open("library_users.txt", ios::app);
    if (!ofs.is_open())
    {
        cout << "注册失败!" << endl;
        Sleep(3000);
        system("cls");
        return;
    }

    // 第一个注册的默认给管理员
    if (isFirstUser)
    {
        ofs << username << " " << password << " 管理员" << endl;
        cout << "管理员注册成功！即将返回初始界面……" << endl;
    }
    else
    {
        ofs << username << " " << password << " 普通用户" << endl;
        cout << "用户注册成功！即将返回初始界面……" << endl;
    }

    ofs.close();
    Sleep(3000);
    system("cls");
}

void userslist::user_login()
{
    string n_name, n_pwd;

    cout << "请输入用户名: ";
    cin >> n_name;
    cout << "请输入密码: ";
    cin >> n_pwd;

    // 从文件重新读取用户列表
    loadUsers();

    for (size_t i = 0; i < users_list.size(); i++)
    {
        if (users_list[i]->getusername() == n_name)
        {
            if (users_list[i]->checkPassword(n_pwd))
            {
                system("cls");
                cout << users_list[i]->getrole() << " " << users_list[i]->getusername() << " 登录成功，欢迎 " << endl;
                users_list[i]->showMenu();
                return;
            }
            else
            {
                system("cls");
                cout << "密码错误！" << endl;
                return;
            }
        }
    }

    system("cls");
    cout << "用户名错误，请重新登录！" << endl;
}

userslist::userslist()
{
    lib = new Library();
}

userslist::~userslist()
{
    for (size_t i = 0; i < users_list.size(); ++i)
    {
        delete users_list[i];
    }
    users_list.clear();

    if (lib)
    {
        delete lib;
        lib = nullptr;
    }
}

void userslist::loadUsers()
{

    for (size_t i = 0; i < users_list.size(); ++i)
    {
        delete users_list[i];
    }
    users_list.clear();

    ifstream ifs;
    ifs.open("library_users.txt", ios::in);

    if (!ifs.is_open())
    {
        return;
    }

    string name;
    string password;
    string role;

    while (ifs >> name >> password >> role)
    {
        if (role == "管理员")
        {
            users_list.push_back(new Administrator(name, password, *lib, *this));
        }
        else if (role == "普通用户")
        {
            users_list.push_back(new NormalUser(name, password, *lib));
        }
    }

    ifs.close();
}

void userslist::SaveUsers()
{
    //写回用户文件
    ofstream ofs;
    ofs.open("library_users.txt", ios::out);

    for (size_t i = 0; i < users_list.size(); ++i)
    {
        users_list[i]->SaveUsers(ofs);
        ofs << endl;
    }

    ofs.close();
}
