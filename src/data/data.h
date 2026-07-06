#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "../include/common.h"
#include <string>
#include <vector>
#include <fstream>
#include <windows.h>
using namespace std;

// 统一数据访问层 — 封装所有文件 I/O 操作
class DataManager {
public:
    // ========== 图书数据 ==========
    static vector<BookInfo> loadBooks(const string& filename = "runtime/my_library.txt");
    static void saveBooks(const vector<BookInfo>& books, const string& filename = "runtime/my_library.txt");

    // ========== 用户数据 ==========
    static vector<UserInfo> loadUsers(const string& filename = "runtime/library_users.txt");
    static void saveUsers(const vector<UserInfo>& users, const string& filename = "runtime/library_users.txt");

    // ========== 借阅记录 ==========
    static vector<BorrowRecord> loadBorrowRecords(const string& username);
    static void saveBorrowRecords(const string& username, const vector<BorrowRecord>& records);
    static void appendBorrowRecord(const string& username, const BorrowRecord& record);
    static vector<BorrowRecord> loadAllBorrowRecords();

    // ========== 罚款数据 ==========
    static vector<FineRecord> loadFines(const string& filename = "runtime/fines.txt");
    static void saveFines(const vector<FineRecord>& fines, const string& filename = "runtime/fines.txt");

    // ========== 反馈数据 ==========
    static vector<Feedback> loadFeedback(const string& filename = "runtime/feedback.txt");
    static void saveFeedback(const vector<Feedback>& feedbacks, const string& filename = "runtime/feedback.txt");

    // ========== 备份与恢复 ==========
    static string createBackup();   // 返回备份目录路径
    static bool restoreFromBackup(const string& backupDir);
    static vector<string> listBackups();
    static bool deleteBackup(const string& backupDir);

    // ========== 工具 ==========
    static bool fileExists(const string& path);

private:
    static string getNextField(const string& line, size_t& pos);
    static CRITICAL_SECTION cs;  // 文件写锁
    static bool csInitialized;
    static void initCS();
};
