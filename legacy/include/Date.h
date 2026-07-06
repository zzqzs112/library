#pragma once
#include <string>
#include <iostream>
#include <ctime>
using namespace std;

// 日期类
class Date
{
    friend ostream& operator<<(ostream& out, Date& d);
private:
    int year;
    int month;
    int day;

public:
    Date(int y = 0, int m = 0, int d = 0);

    void setTime_current();//记录当前时间为入库时间

    int getyear();
    int getmonth();
    int getday();

    string gettime();//接口
};
