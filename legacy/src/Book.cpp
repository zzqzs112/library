#include "../include/Book.h"
#include <Windows.h>
#include <iostream>
#include <iomanip>
using namespace std;

Book::review::review(string r, string c) : reviewer(r), content(c) {}

Book::Book(string t, string a, string isbn, string type, Date date, int s, double m)
    : b_title(t), b_author(a), b_ISBN(isbn), b_type(type), b_date(date), p_stock(s), A_score(m)
{
    // 入库时间默认记录当前日期
    Add_date.setTime_current();
}

void Book::display_review()
{
    // 打印这本书的评论
    cout << "========" << endl;
    cout << rev.size() << "评论：" << endl;
    cout << "========" << endl;
    for (size_t i = 0; i < rev.size(); i++)
    {
        cout << rev[i].reviewer << ":" << rev[i].content << endl;
        cout << "————————————————————————————————————————————————————" << endl;
    }
}
