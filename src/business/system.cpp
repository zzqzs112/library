#define _HAS_STD_BYTE 0
#include <winsock2.h>
#include <ws2tcpip.h>
#include "system.h"
#include <iostream>
#include <fstream>
using namespace std;

#pragma comment(lib, "ws2_32.lib")

// ==================== OverdueManager ====================
OverdueManager::OverdueManager() : hThread(NULL), running(false) {
    InitializeCriticalSection(&cs);
}

void OverdueManager::start() {
    if (running) return;
    running = true;
    hThread = CreateThread(NULL, 0, scanThreadProc, this, 0, NULL);
    cout << "[系统] 逾期检测后台线程已启动（每" << OVERDUE_SCAN_INTERVAL << "秒扫描一次）" << endl;
}

void OverdueManager::stop() {
    running = false;
    if (hThread) {
        WaitForSingleObject(hThread, 3000);
        CloseHandle(hThread);
        hThread = NULL;
    }
}

void OverdueManager::scanNow() { scan(); }

DWORD WINAPI OverdueManager::scanThreadProc(LPVOID lpParam) {
    OverdueManager* self = (OverdueManager*)lpParam;
    while (self->running) {
        self->scan();
        Sleep(OVERDUE_SCAN_INTERVAL * 1000);
    }
    return 0;
}

void OverdueManager::scan() {
    EnterCriticalSection(&cs);

    auto allRecords = DataManager::loadAllBorrowRecords();
    auto existingFines = FineManager::loadAll();
    vector<BorrowRecord> newOverdue;

    time_t now = DateUtil::now();

    for (const auto& r : allRecords) {
        if (r.isReturned == "是") continue; // 已归还，跳过

        time_t borrowTime = DateUtil::parseDate(r.borrowTime);
        int daysDiff = DateUtil::diffDays(now, borrowTime);

        if (daysDiff > BORROW_DAYS) {
            newOverdue.push_back(r);
            int overdueDays = daysDiff - BORROW_DAYS;

            // 查找并更新已有罚款，或创建新罚款
            bool updated = false;
            for (auto& f : existingFines) {
                if (f.username == r.username && f.isbn == r.isbn
                    && f.borrowTime == r.borrowTime && !f.paid) {
                    f.overdueDays = overdueDays;
                    f.amount = overdueDays * FINE_PER_DAY;
                    updated = true;
                    break;
                }
            }

            if (!updated) {
                FineRecord fine = FineManager::generateFine(r, overdueDays);
                existingFines.push_back(fine);
            }
        }
    }

    overdueRecords = newOverdue;
    FineManager::saveAll(existingFines);

    LeaveCriticalSection(&cs);
}

vector<BorrowRecord> OverdueManager::getOverdueRecords() const {
    return overdueRecords;
}

// ==================== FineManager ====================
double FineManager::calculateFine(int overdueDays) {
    return overdueDays * FINE_PER_DAY;
}

FineRecord FineManager::generateFine(const BorrowRecord& record, int overdueDays) {
    FineRecord f;
    f.username = record.username;
    f.bookName = record.bookName;
    f.isbn = record.isbn;
    f.borrowTime = record.borrowTime;
    f.overdueDays = overdueDays;
    f.amount = calculateFine(overdueDays);
    f.paid = false;
    f.paidTime = "NULL";
    return f;
}

vector<FineRecord> FineManager::loadAll() {
    return DataManager::loadFines();
}

void FineManager::saveAll(const vector<FineRecord>& fines) {
    DataManager::saveFines(fines);
}

bool FineManager::payFine(const string& username, const string& isbn, const string& borrowTime) {
    auto fines = loadAll();
    bool found = false;

    for (auto& f : fines) {
        if (f.username == username && f.isbn == isbn
            && f.borrowTime == borrowTime && !f.paid) {
            f.paid = true;
            f.paidTime = DateUtil::nowStr();
            found = true;
            break;
        }
    }

    if (found) {
        saveAll(fines);
        cout << "[罚款] 支付成功！罚款已核销。" << endl;
    }
    return found;
}

vector<FineRecord> FineManager::getUserFines(const string& username) {
    auto all = loadAll();
    vector<FineRecord> result;
    for (const auto& f : all) {
        if (f.username == username) result.push_back(f);
    }
    return result;
}

double FineManager::getUserTotalUnpaid(const string& username) {
    double total = 0.0;
    for (const auto& f : getUserFines(username)) {
        if (!f.paid) total += f.amount;
    }
    return total;
}

vector<FineRecord> FineManager::getAllUnpaid() {
    auto all = loadAll();
    vector<FineRecord> result;
    for (const auto& f : all) {
        if (!f.paid) result.push_back(f);
    }
    return result;
}

// ==================== BackupManager ====================
void BackupManager::backupAsync() {
    CreateThread(NULL, 0, backupThreadProc, NULL, 0, NULL);
}

string BackupManager::backupSync() {
    cout << "[备份] 正在创建备份……" << endl;
    return DataManager::createBackup();
}

DWORD WINAPI BackupManager::backupThreadProc(LPVOID) {
    DataManager::createBackup();
    return 0;
}

vector<string> BackupManager::listBackups() {
    return DataManager::listBackups();
}

bool BackupManager::restore(const string& backupDir) {
    cout << "[恢复] 正在从备份恢复数据……" << endl;
    return DataManager::restoreFromBackup(backupDir);
}

bool BackupManager::deleteBackup(const string& backupDir) {
    return DataManager::deleteBackup(backupDir);
}

// ==================== FeedbackManager ====================
void FeedbackManager::submit(const string& username, const string& content) {
    auto feedbacks = DataManager::loadFeedback();
    Feedback fb;
    fb.id = feedbacks.empty() ? 1 : feedbacks.back().id + 1;
    fb.username = username;
    fb.content = content;
    fb.time = DateUtil::nowStr();
    fb.reply = "NULL";
    fb.replyTime = "NULL";
    feedbacks.push_back(fb);
    DataManager::saveFeedback(feedbacks);
    cout << "[反馈] 反馈提交成功！" << endl;
}

vector<Feedback> FeedbackManager::getAll() {
    return DataManager::loadFeedback();
}

vector<Feedback> FeedbackManager::getByUser(const string& username) {
    auto all = DataManager::loadFeedback();
    vector<Feedback> result;
    for (const auto& fb : all) {
        if (fb.username == username) result.push_back(fb);
    }
    return result;
}

bool FeedbackManager::reply(int feedbackId, const string& replyContent) {
    auto feedbacks = DataManager::loadFeedback();
    bool found = false;
    for (auto& fb : feedbacks) {
        if (fb.id == feedbackId && fb.reply == "NULL") {
            fb.reply = replyContent;
            fb.replyTime = DateUtil::nowStr();
            found = true;
            break;
        }
    }
    if (found) {
        DataManager::saveFeedback(feedbacks);
        cout << "[反馈] 回复成功！" << endl;
    }
    return found;
}

bool FeedbackManager::remove(int feedbackId) {
    auto feedbacks = DataManager::loadFeedback();
    auto it = feedbacks.begin();
    while (it != feedbacks.end()) {
        if (it->id == feedbackId) {
            it = feedbacks.erase(it);
            DataManager::saveFeedback(feedbacks);
            cout << "[反馈] 删除成功！" << endl;
            return true;
        } else { ++it; }
    }
    return false;
}

// ==================== NetworkServer ====================
NetworkServer::NetworkServer() : listenSocket(INVALID_SOCKET), running(false), hThread(NULL) {
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
}

NetworkServer::~NetworkServer() {
    stop();
    WSACleanup();
}

bool NetworkServer::start(int port) {
    if (running) {
        cout << "[网络] 服务器已在运行中。" << endl;
        return false;
    }

    listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSocket == INVALID_SOCKET) {
        cout << "[网络] 创建Socket失败！" << endl;
        return false;
    }

    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(listenSocket, (sockaddr*)&addr, sizeof(addr)) == SOCKET_ERROR) {
        cout << "[网络] 绑定端口 " << port << " 失败！" << endl;
        closesocket(listenSocket);
        return false;
    }

    if (listen(listenSocket, MAX_CLIENTS) == SOCKET_ERROR) {
        cout << "[网络] 监听失败！" << endl;
        closesocket(listenSocket);
        return false;
    }

    running = true;
    hThread = CreateThread(NULL, 0, serverThreadProc, this, 0, NULL);
    cout << "[网络] 服务器已启动，监听端口 " << port << " ……" << endl;
    return true;
}

void NetworkServer::stop() {
    running = false;
    closesocket(listenSocket);
    if (hThread) {
        WaitForSingleObject(hThread, 3000);
        CloseHandle(hThread);
        hThread = NULL;
    }
    for (auto h : clientThreads) {
        TerminateThread(h, 0);
        CloseHandle(h);
    }
    clientThreads.clear();
    cout << "[网络] 服务器已停止。" << endl;
}

DWORD WINAPI NetworkServer::serverThreadProc(LPVOID lpParam) {
    NetworkServer* self = (NetworkServer*)lpParam;
    self->run();
    return 0;
}

DWORD WINAPI NetworkServer::clientThreadProc(LPVOID lpParam) {
    SOCKET clientSock = (SOCKET)(uintptr_t)lpParam;

    char buf[1024];
    int recvLen = recv(clientSock, buf, sizeof(buf) - 1, 0);
    if (recvLen > 0) {
        buf[recvLen] = '\0';
        string request(buf);

        // 简单协议：CMD|PARAM1|PARAM2|...
        // 支持的命令：LOGIN|user|pwd  SEARCH|keyword  BORROW|user|isbn  RETURN|user|isbn
        string response = "ERROR|Unknown command";
        size_t pos1 = request.find('|');
        if (pos1 != string::npos) {
            string cmd = request.substr(0, pos1);

            if (cmd == "LOGIN") {
                // 简单验证
                auto users = DataManager::loadUsers();
                size_t p2 = request.find('|', pos1 + 1);
                string user = request.substr(pos1 + 1, p2 - pos1 - 1);
                string pwd = request.substr(p2 + 1);
                bool ok = false;
                string role = "";
                for (const auto& u : users) {
                    if (u.username == user && u.password == pwd) {
                        ok = true; role = u.role; break;
                    }
                }
                response = ok ? ("OK|" + role) : "ERROR|Invalid credentials";
            }
            else if (cmd == "SEARCH") {
                string keyword = request.substr(pos1 + 1);
                auto books = DataManager::loadBooks();
                string bookList;
                for (const auto& b : books) {
                    if (b.title.find(keyword) != string::npos
                        || b.author.find(keyword) != string::npos
                        || b.isbn.find(keyword) != string::npos) {
                        bookList += b.title + "|" + b.author + "|" + b.isbn + "||";
                    }
                }
                response = "OK|" + (bookList.empty() ? "No results" : bookList);
            }
            else if (cmd == "BORROW") {
                response = "OK|Borrow request received (server-side processing required)";
            }
            else if (cmd == "RETURN") {
                response = "OK|Return request received (server-side processing required)";
            }
        }
        send(clientSock, response.c_str(), (int)response.size(), 0);
    }

    closesocket(clientSock);
    return 0;
}

void NetworkServer::run() {
    while (running) {
        sockaddr_in clientAddr;
        int addrLen = sizeof(clientAddr);
        SOCKET clientSock = accept(listenSocket, (sockaddr*)&clientAddr, &addrLen);
        if (clientSock == INVALID_SOCKET) {
            if (running) cout << "[网络] 接受客户端连接失败！" << endl;
            continue;
        }
        cout << "[网络] 新客户端连接: " << inet_ntoa(clientAddr.sin_addr) << endl;
        HANDLE hClient = CreateThread(NULL, 0, clientThreadProc,
            (LPVOID)(uintptr_t)clientSock, 0, NULL);
        clientThreads.push_back(hClient);
    }
}
