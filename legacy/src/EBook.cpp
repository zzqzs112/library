#include "../include/EBook.h"
#include <Windows.h>
#include <iostream>
#include <iomanip>
#include <fstream>
using namespace std;

e_Book::e_Book(string t, string a, string isbn, string p, string f, Date d, double sco)
    : Book(t, a, isbn, "电子书", d, 0, sco), e_platform(p), e_Fielform(f)
{
}

void e_Book::print_formation()
{
    cout << "书名: " << b_title << endl;
    cout << "作者: " << b_author << endl;
    cout << "ISBN: " << b_ISBN << endl;
    cout << "发行时间: " << b_date << endl;
    cout << "类型：" << e_type << endl;
    cout << "发布平台: " << e_platform << endl;
    cout << "电子书格式: " << e_Fielform << endl;
    cout << "入库时间: " << Book::Add_date << endl;
    cout << "平均评分：" << fixed << setprecision(2) << A_score << endl;
}

void e_Book::save_library(ofstream& ofs)
{
    ofs << "电子书" << "|"
        << b_title << "|"
        << b_author << "|"
        << b_ISBN << "|"
        << e_platform << "|"
        << e_Fielform << "|"
        << b_date << "|"
        << Add_date << "|"
        << A_score << "|";

    ofs << rev.size() << "|";
    for (size_t i = 0; i < rev.size(); ++i) {
        ofs << rev[i].reviewer << "|" << rev[i].content << "|";
    }
}

int e_Book::get_paperbook_stock() { return 0; }
