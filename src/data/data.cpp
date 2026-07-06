#include "data.h"
#include <iostream>
#include <sstream>
#include <fstream>
#include <direct.h>
#include <io.h>
using namespace std;

CRITICAL_SECTION DataManager::cs;
bool DataManager::csInitialized = false;

void DataManager::initCS() {
    if (!csInitialized) {
        InitializeCriticalSection(&cs);
        csInitialized = true;
    }
}

string DataManager::getNextField(const string& line, size_t& pos) {
    size_t sep = line.find('|', pos);
    string field = (sep == string::npos) ? line.substr(pos) : line.substr(pos, sep - pos);
    pos = (sep == string::npos) ? line.size() : sep + 1;
    return field;
}

bool DataManager::fileExists(const string& path) {
    ifstream f(path);
    return f.good();
}

// ==================== 图书 ====================
vector<BookInfo> DataManager::loadBooks(const string& filename) {
    vector<BookInfo> books;
    ifstream ifs(filename);
    if (!ifs.is_open()) return books;

    string line;
    while (getline(ifs, line)) {
        if (line.empty()) continue;
        size_t pos = 0;
        BookInfo b;
        b.type = getNextField(line, pos);
        b.title = getNextField(line, pos);
        b.author = getNextField(line, pos);
        b.isbn = getNextField(line, pos);

        if (b.type == "纸质书") {
            b.publisher = getNextField(line, pos);
            b.extra = getNextField(line, pos);       // location
            b.stock = stoi(getNextField(line, pos));
            b.pubDate = getNextField(line, pos);
            b.addDate = getNextField(line, pos);
            b.avgScore = stod(getNextField(line, pos));
        } else { // 电子书
            b.publisher = getNextField(line, pos);   // platform
            b.extra = getNextField(line, pos);       // file format
            b.stock = 0;
            b.pubDate = getNextField(line, pos);
            b.addDate = getNextField(line, pos);
            b.avgScore = stod(getNextField(line, pos));
        }

        int revCount = stoi(getNextField(line, pos));
        for (int i = 0; i < revCount; i++) {
            string reviewer = getNextField(line, pos);
            string content = getNextField(line, pos);
            b.reviews.push_back({ reviewer, content });
        }
        books.push_back(b);
    }
    ifs.close();
    return books;
}

void DataManager::saveBooks(const vector<BookInfo>& books, const string& filename) {
    initCS();
    EnterCriticalSection(&cs);
    ofstream ofs(filename, ios::trunc);
    for (const auto& b : books) {
        ofs << b.type << "|"
            << b.title << "|"
            << b.author << "|"
            << b.isbn << "|"
            << b.publisher << "|"
            << b.extra << "|";
        if (b.type == "纸质书") {
            ofs << b.stock << "|"
                << b.pubDate << "|"
                << b.addDate << "|"
                << b.avgScore << "|";
        } else {
            ofs << b.pubDate << "|"
                << b.addDate << "|"
                << b.avgScore << "|";
        }
        ofs << b.reviews.size() << "|";
        for (const auto& r : b.reviews) {
            ofs << r.first << "|" << r.second << "|";
        }
        ofs << endl;
    }
    ofs.close();
    LeaveCriticalSection(&cs);
}

// ==================== 用户 ====================
vector<UserInfo> DataManager::loadUsers(const string& filename) {
    vector<UserInfo> users;
    ifstream ifs(filename);
    if (!ifs.is_open()) return users;

    string name, pwd, role;
    while (ifs >> name >> pwd >> role) {
        users.push_back({ name, pwd, role });
    }
    ifs.close();
    return users;
}

void DataManager::saveUsers(const vector<UserInfo>& users, const string& filename) {
    initCS();
    EnterCriticalSection(&cs);
    ofstream ofs(filename, ios::trunc);
    for (const auto& u : users) {
        ofs << u.username << " " << u.password << " " << u.role << endl;
    }
    ofs.close();
    LeaveCriticalSection(&cs);
}

// ==================== 借阅记录 ====================
vector<BorrowRecord> DataManager::loadBorrowRecords(const string& username) {
    vector<BorrowRecord> records;
    string fname = "runtime/" + username + "_borrowRecord.txt";
    ifstream ifs(fname);
    if (!ifs.is_open()) return records;

    string op, name, isbn, btime, isret, rettime;
    while (ifs >> op >> name >> isbn >> btime >> isret >> rettime) {
        records.push_back({ op, name, isbn, btime, isret, rettime, username });
    }
    ifs.close();
    return records;
}

void DataManager::saveBorrowRecords(const string& username, const vector<BorrowRecord>& records) {
    initCS();
    EnterCriticalSection(&cs);
    ofstream ofs("runtime/" + username + "_borrowRecord.txt", ios::trunc);
    for (const auto& r : records) {
        ofs << r.operation << " " << r.bookName << " " << r.isbn << " "
            << r.borrowTime << " " << r.isReturned << " " << r.returnTime << endl;
    }
    ofs.close();
    LeaveCriticalSection(&cs);
}

void DataManager::appendBorrowRecord(const string& username, const BorrowRecord& record) {
    initCS();
    EnterCriticalSection(&cs);
    ofstream ofs("runtime/" + username + "_borrowRecord.txt", ios::app);
    ofs << record.operation << " " << record.bookName << " " << record.isbn << " "
        << record.borrowTime << " " << record.isReturned << " " << record.returnTime << endl;
    ofs.close();
    LeaveCriticalSection(&cs);
}

vector<BorrowRecord> DataManager::loadAllBorrowRecords() {
    vector<BorrowRecord> all;
    // 扫描所有 *_borrowRecord.txt 文件
    WIN32_FIND_DATAA fd;
    HANDLE hFind = FindFirstFileA("runtime\\*_borrowRecord.txt", &fd);
    if (hFind == INVALID_HANDLE_VALUE) return all;

    do {
        string fname = fd.cFileName;
        // 提取用户名（去掉 "_borrowRecord.txt" 后缀）
        string username = fname.substr(0, fname.find("_borrowRecord.txt"));
        auto records = loadBorrowRecords(username);
        all.insert(all.end(), records.begin(), records.end());
    } while (FindNextFileA(hFind, &fd));
    FindClose(hFind);
    return all;
}

// ==================== 罚款 ====================
vector<FineRecord> DataManager::loadFines(const string& filename) {
    vector<FineRecord> fines;
    ifstream ifs(filename);
    if (!ifs.is_open()) return fines;

    string line;
    while (getline(ifs, line)) {
        if (line.empty()) continue;
        size_t pos = 0;
        FineRecord f;
        f.username = getNextField(line, pos);
        f.bookName = getNextField(line, pos);
        f.isbn = getNextField(line, pos);
        f.borrowTime = getNextField(line, pos);
        f.overdueDays = stoi(getNextField(line, pos));
        f.amount = stod(getNextField(line, pos));
        f.paid = (getNextField(line, pos) == "1");
        f.paidTime = getNextField(line, pos);
        fines.push_back(f);
    }
    ifs.close();
    return fines;
}

void DataManager::saveFines(const vector<FineRecord>& fines, const string& filename) {
    initCS();
    EnterCriticalSection(&cs);
    ofstream ofs(filename, ios::trunc);
    for (const auto& f : fines) {
        ofs << f.username << "|" << f.bookName << "|" << f.isbn << "|"
            << f.borrowTime << "|" << f.overdueDays << "|" << f.amount << "|"
            << (f.paid ? "1" : "0") << "|" << f.paidTime << endl;
    }
    ofs.close();
    LeaveCriticalSection(&cs);
}

// ==================== 反馈 ====================
vector<Feedback> DataManager::loadFeedback(const string& filename) {
    vector<Feedback> feedbacks;
    ifstream ifs(filename);
    if (!ifs.is_open()) return feedbacks;

    string line;
    while (getline(ifs, line)) {
        if (line.empty()) continue;
        size_t pos = 0;
        Feedback fb;
        fb.id = stoi(getNextField(line, pos));
        fb.username = getNextField(line, pos);
        fb.content = getNextField(line, pos);
        fb.time = getNextField(line, pos);
        fb.reply = getNextField(line, pos);
        fb.replyTime = getNextField(line, pos);
        feedbacks.push_back(fb);
    }
    ifs.close();
    return feedbacks;
}

void DataManager::saveFeedback(const vector<Feedback>& feedbacks, const string& filename) {
    initCS();
    EnterCriticalSection(&cs);
    ofstream ofs(filename, ios::trunc);
    for (const auto& fb : feedbacks) {
        ofs << fb.id << "|" << fb.username << "|" << fb.content << "|"
            << fb.time << "|" << fb.reply << "|" << fb.replyTime << endl;
    }
    ofs.close();
    LeaveCriticalSection(&cs);
}

// ==================== 备份与恢复 ====================
string DataManager::createBackup() {
    string timestamp = DateUtil::nowStr();
    // 替换冒号为下划线（Windows 文件名不允许冒号）
    for (char& c : timestamp) if (c == '-' || c == ':') c = '_';
    string backupDir = "runtime\\backup\\" + timestamp;

    // 创建目录
    string cmd = "mkdir \"" + backupDir + "\" 2>nul";
    system(cmd.c_str());

    // 复制所有数据文件
    auto dataFiles = { "my_library.txt", "library_users.txt", "feedback.txt", "fines.txt" };
    for (const auto& fname : dataFiles) {
        string src = "runtime/" + string(fname);
        if (fileExists(src)) {
            string ccmd = "copy /Y \"" + src + "\" \"" + backupDir + "\\" + fname + "\" >nul";
            system(ccmd.c_str());
        }
    }

    // 复制所有借阅记录
    WIN32_FIND_DATAA fd;
    HANDLE hFind = FindFirstFileA("runtime\\*_borrowRecord.txt", &fd);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            string fname = fd.cFileName;
            string src = "runtime/" + fname;
            if (fileExists(src)) {
                string ccmd = "copy /Y \"" + src + "\" \"" + backupDir + "\\" + fname + "\" >nul";
                system(ccmd.c_str());
            }
        } while (FindNextFileA(hFind, &fd));
        FindClose(hFind);
    }

    cout << "[备份] 数据已备份到: " << backupDir << endl;
    return backupDir;
}

bool DataManager::restoreFromBackup(const string& backupDir) {
    if (!fileExists(backupDir + "\\my_library.txt") &&
        !fileExists(backupDir + "\\library_users.txt")) {
        cout << "[恢复] 备份目录无效或为空: " << backupDir << endl;
        return false;
    }

    auto restoreFile = [&](const string& fname) {
        string src = backupDir + "\\" + fname;
        string dst = "runtime/" + fname;
        if (fileExists(src)) {
            string cmd = "copy /Y \"" + src + "\" \"" + dst + "\" >nul";
            system(cmd.c_str());
        }
    };

    restoreFile("my_library.txt");
    restoreFile("library_users.txt");
    restoreFile("feedback.txt");
    restoreFile("fines.txt");

    // 恢复借阅记录
    WIN32_FIND_DATAA fd;
    string pattern = backupDir + "\\*_borrowRecord.txt";
    HANDLE hFind = FindFirstFileA(pattern.c_str(), &fd);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            string fname = fd.cFileName;
            string src = backupDir + "\\" + fname;
            string dst = "runtime/" + fname;
            if (fileExists(src)) {
                string cmd = "copy /Y \"" + src + "\" \"" + dst + "\" >nul";
                system(cmd.c_str());
            }
        } while (FindNextFileA(hFind, &fd));
        FindClose(hFind);
    }

    cout << "[恢复] 数据已从 " << backupDir << " 恢复。" << endl;
    return true;
}

vector<string> DataManager::listBackups() {
    vector<string> backups;
    WIN32_FIND_DATAA fd;
    HANDLE hFind = FindFirstFileA("runtime\\backup\\*", &fd);
    if (hFind == INVALID_HANDLE_VALUE) return backups;

    do {
        if (strcmp(fd.cFileName, ".") != 0 && strcmp(fd.cFileName, "..") != 0
            && (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
            backups.push_back("runtime\\backup\\" + string(fd.cFileName));
        }
    } while (FindNextFileA(hFind, &fd));
    FindClose(hFind);
    return backups;
}

bool DataManager::deleteBackup(const string& backupDir) {
    string cmd = "rmdir /S /Q \"" + backupDir + "\"";
    return system(cmd.c_str()) == 0;
}
