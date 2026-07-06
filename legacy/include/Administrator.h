#pragma once
#include "User.h"
using namespace std;

class userslist;
class Library;

class Administrator : public User
{
public:
    Library& l;    
    userslist& u;  // 用户列表

    Administrator(string u, string p, Library& l, userslist& users);

    void showMenu() override;
    void DisplayInfo() override;
    void SaveUsers(ofstream& ofs) override;

private:
    void display_allusers();
    void change_user_permissions();
    void display_all_borrowing_records();
};
