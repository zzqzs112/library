#pragma once
#include <string>
#include <vector>
#include <fstream>
#include "Date.h"
using namespace std;

//书籍基类
class Book
{
public:
    class review
    {
    public:
        string reviewer;
        string content;

        review(string r, string c);
    };

    string b_title;
    string b_author;
    string b_ISBN;
    string b_type;
    Date b_date;
    Date Add_date;
    int p_stock = 0;
    double A_score = 0.0;
    vector<review> rev;
    vector<double> score;

    Book(string t, string a, string isbn, string type, Date date, int s, double m);
    virtual ~Book() {}

    void display_review();

    virtual void print_formation() = 0;
    virtual void save_library(ofstream& ofs) = 0;//保存图书数据到文件
    virtual int get_paperbook_stock() = 0;//提供获得库存的接口
};
