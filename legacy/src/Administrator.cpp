#include "../include/Administrator.h"
#include "../include/Library.h"
#include "../include/UsersList.h"
#include "../include/NormalUser.h"
#include "../include/User.h"
#include <Windows.h>
#include <iostream>
#include <fstream>
using namespace std;

Administrator::Administrator(string u_, string p_, Library& l_, userslist& users_)
    : User(u_, p_, "管理员"), l(l_), u(users_) {}

void Administrator::showMenu()
{
    // 管理员功能入口
    int choice;
    do {
        cout << "\n========== 管理员菜单 ==========" << endl;
        cout << "1. 查看所有书籍" << endl;
        cout << "2. 添加书籍" << endl;
        cout << "3. 删除书籍" << endl;
        cout << "4. 修改书籍信息" << endl;
        cout << "5. 搜索书籍" << endl;
        cout << "6. 查看所有用户" << endl;
        cout << "7. 更改用户权限" << endl;
        cout << "8. 查看借阅记录" << endl;
        cout << "0. 退出登录" << endl;
        cout << "请选择操作: ";
        cin >> choice;

        switch (choice) {
        case 1:
            system("cls");
            l.display_Books();
            break;
        case 2:
            l.Add_books();
            break;
        case 3:
            l.deleteBooks();
            break;
        case 4:
            l.modifyBooks();
            break;
        case 5:
            l.searchBooks();
            break;
        case 6:
            display_allusers();
            break;
        case 7:
            change_user_permissions();
            break;
        case 8:
            display_all_borrowing_records();
            break;
        case 0:
            cout << "退出登录成功！" << endl;
            break;
        default:
            cout << "无效选择，请重新输入！" << endl;
        }
    } while (choice != 0);
}

void Administrator::DisplayInfo()
{
    cout << "管理员" << "\t账号：" << username << "\t密码：" << password;
}

void Administrator::SaveUsers(ofstream& ofs)
{
    ofs << username << " " << password << " " << role;
}

void Administrator::display_allusers()
{

    for (size_t i = 0; i < u.users_list.size(); ++i)
    {
        cout << "[" << i + 1 << "] ";
        u.users_list[i]->DisplayInfo();
        cout << endl;
    }
}

void Administrator::change_user_permissions()
{

    if (u.users_list.empty())
    {
        cout << "当前无用户。" << endl;
        return;
    }

    cout << "=== 更改用户权限 ===" << endl;
    for (size_t i = 0; i < u.users_list.size(); ++i)
    {
        if (u.users_list[i]->getusername() != this->getusername())
        {
            cout << "[" << i + 1 << "] ";
            u.users_list[i]->DisplayInfo();
            cout << endl;
        }
    }

    string target;
    cout << "请输入要更改权限的用户名: ";
    cin >> target;

    if (target == this->getusername())
    {
        cout << "不能更改自己的身份！" << endl;
        return;
    }

    for (size_t i = 0; i < u.users_list.size(); ++i)
    {
        if (u.users_list[i]->getusername() == target)
        {
            string Initial_Password = "12345678";
            string oldRole = u.users_list[i]->getrole();
            string newRole = (oldRole == "管理员") ? "普通用户" : "管理员";

            delete u.users_list[i];

            if (newRole == "管理员")
            {
                u.users_list[i] = new Administrator(target, Initial_Password, l, u);
            }
            else
            {
                u.users_list[i] = new NormalUser(target, Initial_Password, l);
            }

            u.SaveUsers();
            cout << "用户 [" << target << "] 权限已从 " << oldRole << " 更改为 " << newRole << "。密码已重置，请提醒用户及时更改密码！" << endl;
            return;
        }
    }

    cout << "未找到该用户名。" << endl;
}

void Administrator::display_all_borrowing_records()
{    
    if (u.users_list.empty())
    {
        cout << "当前无用户。" << endl;
        return;
    }

    cout << "\n=== 所有用户的借阅记录 ===" << endl;

    for (size_t i = 0; i < u.users_list.size(); ++i)
    {
        ifstream ifs(u.users_list[i]->getusername() + "_borrowRecord.txt", ios::in);
        if (!ifs.is_open())
        {
            cout << "用户 [" << u.users_list[i]->getusername() << "]：未找到借阅记录文件。" << endl;
            continue;
        }

        cout << "用户 [" << u.users_list[i]->getusername() << "] 的记录：" << endl;

        string operate, bookname, isbn, time, isreturn, returntime;
        size_t count = 0;
        while (ifs >> operate >> bookname >> isbn >> time >> isreturn >> returntime)
        {
            ++count;
            cout << "  [" << count << "] "
                << operate << " 书名:" << bookname
                << " ISBN:" << isbn
                << " 借阅时间:" << time
                << " 是否归还:" << isreturn
                << " 归还时间:" << returntime << endl;
        }

        if (count == 0)
        {
            cout << "  无记录。" << endl;
        }
    }
}
