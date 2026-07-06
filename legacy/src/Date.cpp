#include "../include/Date.h"
#include <Windows.h>
using namespace std;

Date::Date(int y, int m, int d) : year(y), month(m), day(d) {}

void Date::setTime_current()
{
    // 取本地时间
    time_t now = time(nullptr);
    tm localTime;
    localtime_s(&localTime, &now);
    year = localTime.tm_year + 1900;
    month = localTime.tm_mon + 1;
    day = localTime.tm_mday;
}

int Date::getyear() { return year; }
int Date::getmonth() { return month; }
int Date::getday() { return day; }

string Date::gettime()
{
    return to_string(year) + "-" + to_string(month) + "-" + to_string(day);
}

ostream& operator<<(ostream& out, Date& d)
{
    out << d.getyear() << "-" << d.getmonth() << "-" << d.getday();
    return out;
}
