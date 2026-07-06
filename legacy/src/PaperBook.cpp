#include "../include/PaperBook.h"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <Windows.h>
using namespace std;

p_Book::p_Book(string t, string a, string isbn, string p, int s, string l, Date d, double sco)
    : Book(t, a, isbn, "纸质书", d, s, sco), p_publisher(p), p_location(l)
{
}

void p_Book::print_formation()
{
    cout << "书名: " << b_title << endl;
    cout << "作者: " << b_author << endl;
    cout << "ISBN: " << b_ISBN << endl;
    cout << "发行时间: " << b_date << endl;
    cout << "类型：" << p_type << endl;
    cout << "出版社: " << p_publisher << endl;
    cout << "藏书位置: " << p_location << endl;
    cout << "入库时间: " << Book::Add_date << endl;
    cout << "库存: " << p_stock << endl;
    cout << "平均评分：" << fixed << setprecision(2) << A_score << endl;
}

void p_Book::save_library(ofstream& ofs)
{
    ofs << "纸质书" << "|"
        << b_title << "|"
        << b_author << "|"
        << b_ISBN << "|"
        << p_publisher << "|"
        << p_location << "|"
        << p_stock << "|"
        << b_date << "|"
        << Add_date << "|"
        << A_score << "|";

    ofs << rev.size() << "|";
    for (size_t i = 0; i < rev.size(); ++i)
    {
        ofs << rev[i].reviewer << "|" << rev[i].content << "|";
    }
}

int p_Book::get_paperbook_stock() { return p_stock; }
