#pragma once
#include "Book.h"
#include <string>
using namespace std;

// 纸质书子类
class p_Book : public Book
{
public:
    string p_type = "纸质书";
    string p_publisher;
    string p_location;

    p_Book(string t, string a, string isbn, string p, int s, string l, Date d, double sco);

    void print_formation() override;
    void save_library(ofstream& ofs) override;
    int get_paperbook_stock() override;
};
