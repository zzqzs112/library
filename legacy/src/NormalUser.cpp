#include "../include/NormalUser.h"
#include "../include/Library.h"
#include "../include/Book.h"
#include "../include/UsersList.h"
#include "../include/Date.h"
#include <fstream>
#include <iostream>
#include <Windows.h>
using namespace std;

string NormalUser::setborrow_filename(string username) { return username + "_borrowRecord"; }

NormalUser::NormalUser(string u, string p, Library& l_) : User(u, p, "普通用户"), l(l_) {}

void NormalUser::showMenu()
{
    
    int choice;
    do {
        cout << "\n========== 用户菜单 ==========" << endl;
        cout << "1. 查看所有书籍" << endl;
        cout << "2. 搜索书籍" << endl;
        cout << "3. 借阅书籍" << endl;
        cout << "4. 归还书籍" << endl;
        cout << "5. 查看借阅历史" << endl;
        cout << "6. 给书籍评论" << endl;
        cout << "7. 给书籍评分" << endl;
        cout << "8. 查看并修改个人信息" << endl;
        cout << "0. 退出登录" << endl;
        cout << "请选择操作: ";
        cin >> choice;
        cin.ignore();
        switch (choice) {
        case 1:
            l.display_Books();
            break;
        case 2:
            l.searchBooks();
            break;
        case 3:
            borrowBooks();
            break;
        case 4:
            returnBooks();
            break;
        case 5:
            display_borrowrecord();
            break;
        case 6:
            write_reviews();
            break;
        case 7:
            write_score();
            break;
        case 8:
            edit_personal_information();
            break;
        case 0:
            system("cls");
            cout << "退出成功！" << endl;
            break;
        default:
            cout << "无效选择，请重新输入！" << endl;
        }
    } while (choice != 0);
}

void NormalUser::SaveUsers(ofstream& ofs)
{
    ofs << username << " " << password << " " << role;
}

void NormalUser::DisplayInfo()
{
    cout << "普通用户 " << "\t账号：" << username << "\t密码：" << password;
}

NormalUser::borrowAndreturn::borrowAndreturn(string o, string n, string i, string t, string isr, string rt)
    : operat(o), name(n), isbn(i), time(t), Isreturn(isr), returntime(rt)
{
}

bool NormalUser::bookIsfound(string keyword)
{
    l.loadlibrary();
    for (size_t i = 0; i < l.books.size(); i++)
    {
        if (l.books[i]->b_title == keyword)
        {
            return 1;
        }
    }
    return 0;
}

void NormalUser::load_borrowrecord()
{
    //释放旧记录
    for (auto* p : list) { delete p; }
    list.clear();
    ifstream ifs(setborrow_filename(username) + ".txt", ios::in);
    string bookoperat;
    string bookname;
    string booktime;
    string bookisbn;
    string Isreturn;
    string returntime;

    while (ifs >> bookoperat >> bookname >> bookisbn >> booktime >> Isreturn >> returntime)
    {
        borrowAndreturn* b = new borrowAndreturn(bookoperat, bookname, bookisbn, booktime, Isreturn, returntime);
        list.push_back(b);
    }
}

void NormalUser::borrowBooks()
{
    int borrowcount = 0;
    load_borrowrecord();
    for (size_t i = 0; i < list.size(); i++)
    {
        if (list[i]->Isreturn == "否") { borrowcount++; }
    }
    if (borrowcount >= 5)
    {
        cout << "您已达到借阅限制，请归还未还书后再借阅！" << endl;
    }
    else {
        l.loadlibrary();
        cout << "请输入你要借的书籍名称：" << endl;
        string keyword;

        getline(cin, keyword); 
        
        vector<Book*>temp;

        if (bookIsfound(keyword))
        {
            for (size_t i = 0; i < l.books.size(); i++)
            {
                if (l.books[i]->b_title == keyword)
                {
                    temp.push_back(l.books[i]);
                }
            }
            for (size_t i = 0; i < temp.size(); i++)
            {
                cout << "[" << i + 1 << "]";
                temp[i]->print_formation();
                cout << endl;
            }

            if (temp.empty())
            {
                cout << "未查找到相关书籍。" << endl;
                return;
            }

            cout << "请输入你要借阅的书籍序号：" << endl;
            int choice;
            cin >> choice; cin.ignore();

            if (choice < 1 || choice >(int)temp.size())
            {
                cout << "序号输入有误！" << endl;
                return;
            }

            if (temp[choice - 1]->b_type == "纸质书" && temp[choice - 1]->get_paperbook_stock() > 0)
            {
                Date date;
                date.setTime_current();
                
                for (size_t i = 0; i < l.books.size(); i++)
                {
                    if (l.books[i]->b_ISBN == temp[choice - 1]->b_ISBN)
                    {
                        l.books[i]->p_stock--;
                        break;
                    }
                }
                BorrowRecord.push_back(temp[choice - 1]);
                l.save_library();
                ofstream ofs;
                ofs.open(setborrow_filename(username) + ".txt", ios::out | ios::app);
                ofs << "borrow " << temp[choice - 1]->b_title << " " << temp[choice - 1]->b_ISBN << " " << date.gettime() << " " << "否" << " " << "NULL" << endl;
                cout << "借阅《" << temp[choice - 1]->b_title << "》成功！" << endl;
                temp.clear();
            }
            else { cout << "书籍数据出错！借阅失败！" << endl; }
        }
        else { cout << "未查找到相关书籍。" << endl; }
    }
}

void NormalUser::returnBooks()//还书
{
    vector<Book*>temp;
    l.loadlibrary();
    cout << "请输入你要还的书籍的ISBN码：" << endl;
    string keyword;
    cin >> keyword; cin.ignore();

    load_borrowrecord();

    for (size_t i = 0; i < list.size(); i++)
    {
        if (list[i]->isbn == keyword && list[i]->Isreturn == "否")
        {
            for (size_t j = 0; j < l.books.size(); j++)
            {
                if (l.books[j]->b_ISBN == list[i]->isbn)
                {
                    l.books[j]->p_stock++;
                    break;
                }
            }
            l.save_library();
            Date d;
            d.setTime_current();
            string returntime = d.gettime();
            list[i]->Isreturn = "是";
            list[i]->returntime = returntime;
            ofstream ofs;
            ofs.open(setborrow_filename(username) + ".txt", ios::out | ios::trunc);
            for (size_t k = 0; k < list.size(); k++)
            {
                ofs << "borrow " << list[k]->name << " " << list[k]->isbn << " " << list[k]->time
                    << " " << list[k]->Isreturn << " " << list[k]->returntime << endl;
            }
            cout << "还书成功！" << endl;
            break;
        }
        else if (i == list.size() - 1)
        {
            cout << "未查询到相关借阅记录！" << endl;
        }
    }
}

void NormalUser::display_borrowrecord()
{
    load_borrowrecord();

    for (size_t i = 0; i < list.size(); i++)
    {
        cout << "[" << i + 1 << "]" << "borrow " << "借阅书籍:" << list[i]->name << " " << "ISBN:" << list[i]->isbn << " " << "借阅时间:" << list[i]->time << " " << "是否归还:" << list[i]->Isreturn << " " << "归还时间:" << list[i]->returntime << endl;
    }
}

void NormalUser::write_reviews()//写评论
{
    string keyword;
    string review;
    vector<Book*>temp;
    cout << "请输入你要评论的书籍：" << endl;

    getline(cin, keyword);
    
    if (bookIsfound(keyword))
    {
        for (size_t i = 0; i < l.books.size(); i++)
        {
            if (l.books[i]->b_title == keyword)
            {
                temp.push_back(l.books[i]);
            }
        }
        for (size_t i = 0; i < temp.size(); i++)
        {
            cout << "[" << i + 1 << "]";
            temp[i]->print_formation();
            cout << endl;
        }

        if (temp.empty())
        {
            cout << "未找到相关书籍！" << endl;
            return;
        }

        cout << "请输入你要评论的书籍序号：";
        int choice;
        cin >> choice; cin.ignore();

        // 防越界
        if (choice < 1 || choice >(int)temp.size())
        {
            cout << "序号输入有误！" << endl;
            return;
        }

        cout << "请输入评论：" << endl;

        getline(cin, review);
        
        for (size_t i = 0; i < l.books.size(); i++)
        {
            if (l.books[i]->b_ISBN == temp[choice - 1]->b_ISBN)
            {
                l.books[i]->rev.push_back(Book::review(this->getusername(), review));
                break;
            }
        }
        cout << "评论发布成功！" << endl;
        l.save_library();
    }
    else
    {
        cout << "未找到相关书籍！" << endl;
    }
}

void NormalUser::write_score()//写评分
{
    string keyword;
    vector<Book*> temp;

    cout << "请输入你要评分的书籍：" << endl;

    getline(cin, keyword);

    l.loadlibrary();
    for (size_t i = 0; i < l.books.size(); ++i)
    {
        if (l.books[i]->b_title == keyword)
        {
            temp.push_back(l.books[i]);
        }
    }

    if (temp.empty())
    {
        cout << "未找到相关书籍！" << endl;
        return;
    }

    for (size_t i = 0; i < temp.size(); ++i)
    {
        cout << "[" << (i + 1) << "]";
        temp[i]->print_formation();
        cout << endl;
    }

    cout << "请输入你要评分的书籍序号：";
    int choice = 0;
    cin >> choice;
    cin.ignore();

    if (choice < 1 || choice> temp.size())
    {
        cout << "输入序号无效！" << endl;
        return;
    }

    double rating = 0.0;
    cout << "请输入评分(1.0 ~ 5.0)：";
    cin >> rating;
    cin.ignore();

    if (rating < 1.0 || rating > 5.0)
    {
        cout << "评分范围不合法，评分失败！" << endl;
        return;
    }
    else
    {
        int target = -1;
        for (size_t i = 0; i < l.books.size(); i++)
        {
            if (l.books[i]->b_ISBN == temp[choice - 1]->b_ISBN)
            {
                target = (int)i;
            }
        }
        // 评分
        //l.books[target]->score.push_back(rating);
        //double sum = 0.0;
        //for (double s : l.books[target]->score) sum += s;
        l.books[target]->A_score = (l.books[target]->A_score+rating) / 2;
        l.save_library();
        temp.clear();
    } 
}

void NormalUser::edit_personal_information()
{
    string newname;
    string newpwd;
    int choice;
    userslist ul;
    this->DisplayInfo();
    do
    {
        cout << endl;
        cout << "请选择操作：" << endl;
        cout << "1.修改密码" << endl;
        cout << "0.退出程序" << endl;
        cin >> choice;
        switch (choice)
        {
        case 1:
            cout << "请输入新密码：" << endl;
            cin >> newpwd;
            this->password = newpwd;

            //同步到用户文件
            ul.loadUsers();
            for (size_t i = 0; i < ul.users_list.size(); ++i)
            {
                if (ul.users_list[i]->getusername() == this->username)
                {
                    delete ul.users_list[i];
                    ul.users_list[i] = new NormalUser(this->username, this->password, l);
                    break;
                }
            }
            ul.SaveUsers();
            cout << "修改成功！" << endl;
            choice = 0;
            system("cls");
            cout << "信息重置成功!" << endl;
            break;
        case 0:
            break;
        default:
            break;
        }
    } while (choice != 0);
}
