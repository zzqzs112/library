#pragma once
#include "Book.h"
#include <string>
using namespace std;

// 电子书子类
class e_Book : public Book
{
public:
    string e_type = "电子书";
    string e_platform;
    string e_Fielform;

    e_Book(string t, string a, string isbn, string p, string f, Date d, double sco);//构造

    void print_formation() override;
    void save_library(ofstream& ofs) override;//保存图书数据
    int get_paperbook_stock() override;//获取库存的接口
};
