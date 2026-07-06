#include "../include/Library.h"
#include "../include/PaperBook.h"
#include "../include/EBook.h"
#include <Windows.h>
#include <fstream>
#include <sstream>
#include <iostream>
using namespace std;

Library::Library()
{
    // 查看是否为空
    ifstream ifs("my_library.txt", ios::in);
    char ch;
    ifs >> ch;
    if (!ifs.is_open() || ifs.eof())
    {
        this->LibraryIsEmpty = true;
        ifs.close();
        return;
    }
}

Library::~Library()
{
    for (Book* b : books) { delete b; }
    books.clear();
}

string Library::getNextstr(string& line, size_t& pos)
{
    size_t separatorPos = line.find('|', pos);
    string str = (separatorPos == string::npos) ? line.substr(pos) : line.substr(pos, separatorPos - pos);
    pos = (separatorPos == string::npos) ? line.size() : separatorPos + 1;
    return str;
}

void Library::display_Books()
{
    system("cls");
    loadlibrary();
    cout << "=== 所有书籍 ===" << endl;
    if (books.empty()) {
        cout << "图书馆暂无书籍" << endl;
        return;
    }

    for (size_t i = 0; i < books.size(); i++) {
        cout << "[" << i + 1 << "] ";
        books[i]->print_formation();
        cout << endl;
    }
}

void Library::Add_books()
{
    string b_title;
    string b_author;
    string b_ISBN;
    int year = 0, month = 0, day = 0;
    string e_type = "电子书";
    string e_platform;
    string e_Fielform;
    string p_type = "纸质书";
    string p_publisher;
    string p_location;
    int p_stock;
    int choice;
    double sco = 0.0;

    system("cls");
    loadlibrary();
    cout << "\n=== 添加书籍 ===" << endl;
    cout << "选择书籍类型: 1.纸质书 2.电子书: " << endl;
    cin >> choice;
    cin.ignore();

    if (choice != 1 && choice != 2)
    {
        cout << "输入格式有误，添加书籍失败！" << endl;
    }
    else
    {
        cout << "书名: "; getline(cin, b_title);
        cout << "作者: "; getline(cin, b_author);
        cout << "ISBN: ";
        string temp;
        bool isbnIsonly = false;
        do
        {
            getline(cin, temp);
            bool found = false;
            for (size_t i = 0; i < books.size(); ++i)
            {
                if (books[i]->b_ISBN == temp)
                {
                    cout << "该ISBN已存在，请重新输入！" << endl;
                    found = true;
                    break;
                }
            }
            if (!found) {
                isbnIsonly = true;
                b_ISBN = temp;
            }
        } while (!isbnIsonly);

        cout << "发行年份: "; cin >> year;
        cout << "发行月份: "; cin >> month;
        cout << "发行日期: "; cin >> day;
        cin.ignore();

        Date b_date(year, month, day);

        if (choice == 1) {
            cout << "出版社: "; getline(cin, p_publisher);
            cout << "藏书位置: "; getline(cin, p_location);
            cout << "库存: ";
            cin >> p_stock;
            books.push_back(new p_Book(b_title, b_author, b_ISBN, p_publisher, p_stock, p_location, b_date, sco));
            cout << "添加纸质书成功！" << endl;
        }
        else if (choice == 2)
        {
            cout << "发布平台: ";
            getline(cin, e_platform);
            cout << "储存格式: ";
            getline(cin, e_Fielform);
            books.push_back(new e_Book(b_title, b_author, b_ISBN, e_platform, e_Fielform, b_date, sco));
            cout << "添加电子书成功！" << endl;
        }
        save_library();
    }
}

void Library::deleteBooks()
{
    int choice;
    string keyword;
    if (books.empty()) {
        cout << "图书馆暂无书籍可以删除" << endl;
        return;
    }
    else
    {
        cout << "\n=== 删除书籍 ===" << endl;
        cout << "1. 按书名删除" << endl;
        cout << "2. 按作者删除" << endl;
        cout << "3. 按ISBN删除" << endl;
        cout << "请选择删除方式: ";
        cin >> choice;
        cin.ignore();
        if (choice != 1 && choice != 2 && choice != 3)
        {
            cout << "输入有误，请重新输入。" << endl;
        }
        else
        {
            cout << "请输入关键词: ";
            getline(cin, keyword);

            switch (choice)
            {
            case 1:
                for (size_t i = 0; i < books.size(); i++)
                {
                    if (books[i]->b_title == keyword)
                    {
                        cout << "《" << books[i]->b_title << "》删除成功";
                        books.erase(books.begin() + i);
                        save_library();
                    }
                }
                break;
            case 2:
            {
                size_t i = 0;
                cout << books[i]->b_author << "的所有书籍删除成功";
                for (; i < books.size(); i++)
                {
                    if (books[i]->b_author == keyword)
                    {
                        books.erase(books.begin() + i);
                        save_library();
                    }
                }
                break;
            }
            case 3:
                for (size_t i = 0; i < books.size(); i++)
                {
                    if (books[i]->b_ISBN == keyword)
                    {
                        cout << "ISBN为" << books[i]->b_ISBN << "的书籍删除成功";
                        books.erase(books.begin() + i);
                        save_library();
                    }
                }
                break;
            }
        }
    }
}

void Library::modifyBooks()
{
    loadlibrary();
    if (books.empty()) { cout << "图书馆暂无书籍可以修改" << endl; return; }
    cout << "输入你要修改的书籍的ISBN: ";
    string keyword; cin >> keyword; cin.ignore();

    //查找索引
    int idx = -1;
    for (size_t i = 0; i < books.size(); ++i)
        if (books[i]->b_ISBN == keyword) { idx = (int)i; break; }

    if (idx == -1) { cout << "查找失败！请返回主界面重试！" << endl; return; }

    //删除旧书，重新添加
    delete books[idx];
    books.erase(books.begin() + idx);
    save_library();
    cout << "请重新添加书籍：" << endl;
    Add_books();
    cout << "重新写入书籍成功！" << endl;
    save_library();
}

void Library::searchBooks()
{
    int choice;
    string keyword;
    loadlibrary();
    if (books.empty()) {
        cout << "图书馆暂无书籍" << endl;
        return;
    }
    else
    {
        cout << "\n=== 查找书籍 ===" << endl;
        cout << "1. 按书名查找" << endl;
        cout << "2. 按作者查找" << endl;
        cout << "3. 按ISBN查找" << endl;
        cout << "请选择查找方式: ";
        cin >> choice;
        cin.ignore();

        cout << "请输入关键词: ";
        getline(cin, keyword);

        if (choice == 1 || choice == 2 || choice == 3)
        {
            switch (choice)
            {
            case 1:
                for (size_t i = 0; i < books.size(); i++)
                {
                    if (books[i]->b_title == keyword)
                    {
                        cout << "[" << i + 1 << "]";
                        books[i]->print_formation();
                        cout << endl;
                        books[i]->display_review();
                        cout << endl;
                    }
                }
                cout << "查找完成！" << endl;
                break;
            case 2:
            {
                size_t i = 0;
                for (; i < books.size(); i++)
                {
                    if (books[i]->b_author == keyword)
                    {
                        cout << "[" << i + 1 << "]";
                        books[i]->print_formation();
                        cout << endl;
                        books[i]->display_review();
                        cout << endl;
                    }
                }
                cout << "查找完成！" << endl;
                break;
            }
            case 3:
                for (size_t i = 0; i < books.size(); i++)
                {
                    if (books[i]->b_ISBN == keyword)
                    {
                        cout << "[" << i + 1 << "]";
                        books[i]->print_formation();
                        cout << endl;
                        books[i]->display_review();
                        cout << endl;
                    }
                }
                cout << "查找完成！" << endl;
                break;
            }
            if (choice != 1 && choice != 2 && choice != 3)
            {
                cout << "输入有误，请重新输入。" << endl;
            }
        }
    }
}

void Library::loadlibrary()
{
    // 释放对象
    for (Book* b : books) { delete b; }
    books.clear();

    ifstream ifs("my_library.txt");
    if (!ifs.is_open())
    {
        cout << "无法打开文件 my_library.txt，请检查文件路径或工作目录。" << endl;
        return;
    }

    string title, author, isbn, publisher, location, platform, Fielform;
    int stock = 0;
    string pubDateStr, addDateStr;
    int year = 0, month = 0, day = 0;
    string line;
    int review_count = 0;
    long double Ascore = 0;
    char ch;

    while (getline(ifs, line))
    {
        if (line.empty()) { continue; };

        size_t pos = 0;

        string bookType = getNextstr(line, pos);
        if (bookType == "纸质书")
        {
            title = getNextstr(line, pos);
            author = getNextstr(line, pos);
            isbn = getNextstr(line, pos);
            publisher = getNextstr(line, pos);
            location = getNextstr(line, pos);
            stock = stoi(getNextstr(line, pos));

            pubDateStr = getNextstr(line, pos);

            istringstream iss1(pubDateStr);
            iss1 >> year >> ch >> month >> ch >> day;
            Date pubDate(year, month, day);

            addDateStr = getNextstr(line, pos);
            istringstream iss2(addDateStr);
            iss2 >> year >> ch >> month >> ch >> day;
            Date addDate(year, month, day);

            Ascore = stod(getNextstr(line, pos));

            p_Book* paperBook = new p_Book(title, author, isbn, publisher, stock, location, pubDate, Ascore);
            paperBook->Add_date = addDate;

            review_count = stoi(getNextstr(line, pos));
            if (review_count != 0)
            {
                for (int i = 0; i < review_count; i++)
                {
                    string name = getNextstr(line, pos);
                    string content = getNextstr(line, pos);
                    paperBook->rev.push_back(Book::review(name, content));
                }
            }
            books.push_back(paperBook);
        }
        else if (bookType == "电子书")
        {
            title = getNextstr(line, pos);
            author = getNextstr(line, pos);
            isbn = getNextstr(line, pos);
            platform = getNextstr(line, pos);
            Fielform = getNextstr(line, pos);

            pubDateStr = getNextstr(line, pos);

            istringstream iss3(pubDateStr);
            iss3 >> year >> ch >> month >> ch >> day;
            Date pubDate(year, month, day);
            addDateStr = getNextstr(line, pos);
            istringstream iss4(addDateStr);
            iss4 >> year >> ch >> month >> ch >> day;
            Date addDate(year, month, day);

            Ascore = stod(getNextstr(line, pos));

            e_Book* eBook = new e_Book(title, author, isbn, platform, Fielform, pubDate, Ascore);
            eBook->Add_date = addDate;

            review_count = stoi(getNextstr(line, pos));
            if (review_count != 0)
            {
                for (int i = 0; i < review_count; i++)
                {
                    string name = getNextstr(line, pos);
                    string content = getNextstr(line, pos);
                    eBook->rev.push_back(Book::review(name, content));
                }
            }
            books.push_back(eBook);
        }
    }
    ifs.close();
}

void Library::save_library()
{
    ofstream ofs;
    ofs.open("my_library.txt", ios::trunc);

    for (size_t i = 0; i < books.size(); i++)
    {
        Book* b = books[i];
        b->save_library(ofs);
        ofs << endl;
    }

    this->LibraryIsEmpty = false;
    ofs.close();
}
