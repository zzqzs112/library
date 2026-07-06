#pragma once
#define _HAS_STD_BYTE 0
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include "../include/common.h"
#include "../data/data.h"
#include <string>
#include <vector>
#include <windows.h>
using namespace std;

// ========== 逾期管理器 ==========
class OverdueManager {
public:
    OverdueManager();

    void start();   // 启动后台扫描线程
    void stop();    // 停止后台线程
    void scanNow(); // 手动触发一次扫描

    bool isRunning() const { return running; }
    vector<BorrowRecord> getOverdueRecords() const;

private:
    static DWORD WINAPI scanThreadProc(LPVOID lpParam);
    void scan();

    HANDLE hThread;
    volatile bool running;
    CRITICAL_SECTION cs;
    vector<BorrowRecord> overdueRecords; // 缓存逾期记录
};

// ========== 罚款管理器 ==========
class FineManager {
public:
    // 计算逾期罚款
    static double calculateFine(int overdueDays);

    // 从借阅记录生成罚款记录
    static FineRecord generateFine(const BorrowRecord& record, int overdueDays);

    // 加载/保存
    static vector<FineRecord> loadAll();
    static void saveAll(const vector<FineRecord>& fines);

    // 支付罚款
    static bool payFine(const string& username, const string& isbn, const string& borrowTime);

    // 查询某用户的罚款
    static vector<FineRecord> getUserFines(const string& username);
    static double getUserTotalUnpaid(const string& username);

    // 获取全部未支付罚款
    static vector<FineRecord> getAllUnpaid();
};

// ========== 备份管理器 ==========
class BackupManager {
public:
    // 异步备份（在新线程中执行）
    static void backupAsync();
    // 同步备份
    static string backupSync();

    // 获取备份列表
    static vector<string> listBackups();

    // 恢复
    static bool restore(const string& backupDir);
    static bool deleteBackup(const string& backupDir);

private:
    static DWORD WINAPI backupThreadProc(LPVOID lpParam);
};

// ========== 反馈管理器 ==========
class FeedbackManager {
public:
    // 提交反馈
    static void submit(const string& username, const string& content);

    // 获取全部反馈
    static vector<Feedback> getAll();

    // 获取某用户的反馈
    static vector<Feedback> getByUser(const string& username);

    // 管理员回复
    static bool reply(int feedbackId, const string& replyContent);

    // 删除反馈
    static bool remove(int feedbackId);
};

// ========== 网络服务器 ==========
class NetworkServer {
public:
    NetworkServer();
    ~NetworkServer();

    bool start(int port = NETWORK_PORT);
    void stop();
    bool isRunning() const { return running; }

private:
    static DWORD WINAPI serverThreadProc(LPVOID lpParam);
    static DWORD WINAPI clientThreadProc(LPVOID lpParam);
    void run();

    SOCKET listenSocket;
    volatile bool running;
    HANDLE hThread;
    vector<HANDLE> clientThreads;
};
