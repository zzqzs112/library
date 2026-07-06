#pragma once
#include <vector>
#include <string>
using namespace std;

class User;
class Library;

class userslist
{
public:
    vector<User*> users_list; // 当前加载的用户列表
    Library* lib = nullptr;  

    bool usersIsEmpty();
    bool userIsfound(string n_name, string n_pwd);
    void user_register();
    void user_login();

    userslist();
    ~userslist();

    void loadUsers();
    void SaveUsers();

};
