#pragma once
#define _HAS_STD_BYTE 0
#include <string>
#include <vector>
#include <ctime>
using namespace std;

// ========== 常量定义 ==========
const double FINE_PER_DAY = 0.5;          // 每天罚款金额（元）
const int BORROW_LIMIT = 5;               // 最大借阅数量
const int BORROW_DAYS = 30;               // 借阅期限（天）
const int OVERDUE_SCAN_INTERVAL = 60;     // 逾期扫描间隔（秒）
const int NETWORK_PORT = 8888;            // 网络服务端口
const int MAX_CLIENTS = 10;               // 最大客户端连接数

// ========== 枚举定义 ==========
enum BookType { PAPER_BOOK, E_BOOK };
enum BorrowStatus { BORROWED, RETURNED, OVERDUE };
enum UserRole { ROLE_ADMIN, ROLE_USER };

// ========== 日期工具 ==========
struct DateUtil {
    static string timeToStr(time_t t) {
        tm local;
        localtime_s(&local, &t);
        char buf[32];
        sprintf_s(buf, "%d-%d-%d", local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
        return string(buf);
    }
    static time_t now() { return time(nullptr); }
    static string nowStr() { return timeToStr(now()); }
    static int diffDays(time_t t1, time_t t2) {
        return (int)(difftime(t1, t2) / 86400);
    }
    // 解析 "YYYY-M-D" 格式字符串为 time_t
    static time_t parseDate(const string& s) {
        tm t = {};
        int y = 0, m = 0, d = 0;
        sscanf_s(s.c_str(), "%d-%d-%d", &y, &m, &d);
        t.tm_year = y - 1900;
        t.tm_mon = m - 1;
        t.tm_mday = d;
        t.tm_hour = 0; t.tm_min = 0; t.tm_sec = 0;
        return mktime(&t);
    }
    // 按月统计标签 "YYYY-MM"
    static string yearMonth(time_t t) {
        tm local;
        localtime_s(&local, &t);
        char buf[16];
        sprintf_s(buf, "%d-%02d", local.tm_year + 1900, local.tm_mon + 1);
        return string(buf);
    }
};

// ========== 数据结构 ==========

// 图书信息
struct BookInfo {
    string title;
    string author;
    string isbn;
    string type;        // "纸质书" or "电子书"
    string publisher;   // 纸质书：出版社；电子书：平台
    string extra;       // 纸质书：位置；电子书：文件格式
    int stock = 0;
    string pubDate;     // 出版日期
    string addDate;     // 入库日期
    double avgScore = 0.0;
    vector<pair<string, string>> reviews; // (reviewer, content)
};

// 用户信息
struct UserInfo {
    string username;
    string password;
    string role;  // "管理员" or "普通用户"
};

// 借阅记录
struct BorrowRecord {
    string operation;   // "borrow"
    string bookName;
    string isbn;
    string borrowTime;  // YYYY-M-D
    string isReturned;  // "是" or "否"
    string returnTime;  // "NULL" or date
    string username;    // 借阅者
};

// 罚款记录
struct FineRecord {
    string username;
    string bookName;
    string isbn;
    string borrowTime;
    int overdueDays = 0;
    double amount = 0.0;
    bool paid = false;
    string paidTime;
};

// 反馈信息
struct Feedback {
    int id = 0;
    string username;
    string content;
    string time;
    string reply;       // 管理员回复
    string replyTime;
};
