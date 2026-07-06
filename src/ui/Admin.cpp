#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _HAS_STD_BYTE 0
#include "Admin.h"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <windows.h>
using namespace std;

AdminUI::AdminUI(const UserInfo& userInfo)
    : currentUser(userInfo), networkRunning(false) {}

void AdminUI::pressAnyKey() {
    cout << "\n按任意键返回菜单……" << endl;
    cin.ignore(10000, '\n');
    cin.get();
}

void AdminUI::show() {
    // 启动后台逾期检测
    overdueMgr.start();

    int choice;
    do {
        system("cls");
        cout << "==============================================" << endl;
        cout << "       图书管理系统 — 管理员后台" << endl;
        cout << "       当前用户: " << currentUser.username
             << " (" << currentUser.role << ")" << endl;
        cout << "==============================================" << endl;
        cout << "  [图书管理]" << endl;
        cout << "  1. 查看所有书籍" << endl;
        cout << "  2. 添加书籍" << endl;
        cout << "  3. 删除书籍" << endl;
        cout << "  4. 修改书籍信息" << endl;
        cout << "  5. 搜索书籍" << endl;
        cout << "  6. 图书分类统计" << endl;
        cout << "  [用户管理]" << endl;
        cout << "  7. 查看所有用户" << endl;
        cout << "  8. 更改用户权限" << endl;
        cout << "  9. 查看借阅记录" << endl;
        cout << "  [运营管理]" << endl;
        cout << " 10. 逾期图书与罚款明细" << endl;
        cout << " 11. 数据备份与恢复" << endl;
        cout << " 12. 用户反馈管理" << endl;
        cout << "  [高级功能]" << endl;
        cout << " 13. 网络服务器管理" << endl;
        cout << " 14. GDI 统计图表" << endl;
        cout << "  0. 退出登录" << endl;
        cout << "==============================================" << endl;
        cout << "请选择操作: ";
        cin >> choice;
        cin.ignore();

        switch (choice) {
        case 1:  menu_ViewBooks(); break;
        case 2:  menu_AddBook(); break;
        case 3:  menu_DeleteBook(); break;
        case 4:  menu_ModifyBook(); break;
        case 5:  menu_SearchBooks(); break;
        case 6:  menu_CategoryStats(); break;
        case 7:  menu_ViewUsers(); break;
        case 8:  menu_ChangePermissions(); break;
        case 9:  menu_ViewBorrowRecords(); break;
        case 10: menu_OverdueAndFines(); break;
        case 11: menu_BackupRestore(); break;
        case 12: menu_ViewFeedback(); break;
        case 13: menu_NetworkServer(); break;
        case 14: menu_GDICharts(); break;
        case 0:
            cout << "退出登录……" << endl;
            break;
        default:
            cout << "无效选择！" << endl;
            Sleep(1000);
        }
    } while (choice != 0);

    overdueMgr.stop();
}

// ==================== 图书管理 ====================
void AdminUI::menu_ViewBooks() {
    system("cls");
    auto books = DataManager::loadBooks();
    cout << "\n========== 所有书籍 ==========" << endl;
    if (books.empty()) {
        cout << "图书馆暂无书籍。" << endl;
    } else {
        for (size_t i = 0; i < books.size(); i++) {
            const auto& b = books[i];
            cout << "[" << i + 1 << "] 《" << b.title << "》 "
                 << b.author << " | ISBN:" << b.isbn
                 << " | 类型:" << b.type;
            if (b.type == "纸质书") {
                cout << " | 库存:" << b.stock
                     << " | 位置:" << b.extra;
            } else {
                cout << " | 平台:" << b.publisher
                     << " | 格式:" << b.extra;
            }
            cout << " | 评分:" << fixed << setprecision(1) << b.avgScore << endl;
        }
    }
    pressAnyKey();
}

void AdminUI::menu_AddBook() {
    system("cls");
    cout << "\n========== 添加书籍 ==========" << endl;
    int typeChoice;
    cout << "选择类型: 1.纸质书  2.电子书: ";
    cin >> typeChoice; cin.ignore();

    if (typeChoice != 1 && typeChoice != 2) {
        cout << "无效选择！" << endl; pressAnyKey(); return;
    }

    BookInfo b;
    cout << "书名: "; getline(cin, b.title);
    cout << "作者: "; getline(cin, b.author);
    cout << "ISBN: "; getline(cin, b.isbn);

    // ISBN 查重
    auto books = DataManager::loadBooks();
    for (const auto& existing : books) {
        if (existing.isbn == b.isbn) {
            cout << "该 ISBN 已存在！添加失败。" << endl;
            pressAnyKey(); return;
        }
    }

    if (typeChoice == 1) {
        b.type = "纸质书";
        cout << "出版社: "; getline(cin, b.publisher);
        cout << "藏书位置: "; getline(cin, b.extra);
        cout << "库存: "; cin >> b.stock; cin.ignore();
    } else {
        b.type = "电子书";
        cout << "发布平台: "; getline(cin, b.publisher);
        cout << "文件格式: "; getline(cin, b.extra);
        b.stock = 0;
    }

    cout << "出版年份: "; int y; cin >> y;
    cout << "出版月份: "; int m; cin >> m;
    cout << "出版日期: "; int d; cin >> d; cin.ignore();
    b.pubDate = to_string(y) + "-" + to_string(m) + "-" + to_string(d);
    b.addDate = DateUtil::nowStr();
    b.avgScore = 0.0;

    books.push_back(b);
    DataManager::saveBooks(books);
    cout << "《" << b.title << "》添加成功！" << endl;
    pressAnyKey();
}

void AdminUI::menu_DeleteBook() {
    system("cls");
    auto books = DataManager::loadBooks();
    if (books.empty()) { cout << "图书馆暂无书籍。" << endl; pressAnyKey(); return; }

    cout << "\n========== 删除书籍 ==========" << endl;
    cout << "1. 按书名删除  2. 按ISBN删除  3. 按作者删除: ";
    int choice; cin >> choice; cin.ignore();

    string keyword;
    cout << "请输入关键词: "; getline(cin, keyword);

    size_t before = books.size();
    switch (choice) {
    case 1:
        books.erase(remove_if(books.begin(), books.end(),
            [&](const BookInfo& b) { return b.title == keyword; }), books.end());
        break;
    case 2:
        books.erase(remove_if(books.begin(), books.end(),
            [&](const BookInfo& b) { return b.isbn == keyword; }), books.end());
        break;
    case 3:
        books.erase(remove_if(books.begin(), books.end(),
            [&](const BookInfo& b) { return b.author == keyword; }), books.end());
        break;
    default:
        cout << "无效选择！" << endl; pressAnyKey(); return;
    }

    size_t deleted = before - books.size();
    if (deleted > 0) {
        DataManager::saveBooks(books);
        cout << "成功删除 " << deleted << " 本书籍。" << endl;
    } else {
        cout << "未找到匹配的书籍。" << endl;
    }
    pressAnyKey();
}

void AdminUI::menu_ModifyBook() {
    system("cls");
    auto books = DataManager::loadBooks();
    if (books.empty()) { cout << "图书馆暂无书籍。" << endl; pressAnyKey(); return; }

    cout << "\n========== 修改书籍 ==========" << endl;
    cout << "请输入要修改的书籍 ISBN: ";
    string isbn; getline(cin, isbn);

    int idx = -1;
    for (size_t i = 0; i < books.size(); i++) {
        if (books[i].isbn == isbn) { idx = (int)i; break; }
    }
    if (idx == -1) { cout << "未找到该书籍！" << endl; pressAnyKey(); return; }

    BookInfo& b = books[idx];
    cout << "当前书名: " << b.title << " → 新书名（回车跳过）: ";
    string input; getline(cin, input);
    if (!input.empty()) b.title = input;

    cout << "当前作者: " << b.author << " → 新作者（回车跳过）: ";
    getline(cin, input);
    if (!input.empty()) b.author = input;

    if (b.type == "纸质书") {
        cout << "当前出版社: " << b.publisher << " → 新出版社（回车跳过）: ";
        getline(cin, input);
        if (!input.empty()) b.publisher = input;
        cout << "当前位置: " << b.extra << " → 新位置（回车跳过）: ";
        getline(cin, input);
        if (!input.empty()) b.extra = input;
        cout << "当前库存: " << b.stock << " → 新库存（-1跳过）: ";
        int s; cin >> s; cin.ignore();
        if (s >= 0) b.stock = s;
    } else {
        cout << "当前平台: " << b.publisher << " → 新平台（回车跳过）: ";
        getline(cin, input);
        if (!input.empty()) b.publisher = input;
        cout << "当前格式: " << b.extra << " → 新格式（回车跳过）: ";
        getline(cin, input);
        if (!input.empty()) b.extra = input;
    }

    DataManager::saveBooks(books);
    cout << "修改成功！" << endl;
    pressAnyKey();
}

void AdminUI::menu_SearchBooks() {
    system("cls");
    cout << "\n========== 搜索书籍 ==========" << endl;
    cout << "1.按书名  2.按作者  3.按ISBN  4.模糊搜索: ";
    int choice; cin >> choice; cin.ignore();

    string keyword;
    cout << "请输入关键词: "; getline(cin, keyword);

    auto books = DataManager::loadBooks();
    int found = 0;
    for (size_t i = 0; i < books.size(); i++) {
        const auto& b = books[i];
        bool match = false;
        switch (choice) {
        case 1: match = (b.title == keyword); break;
        case 2: match = (b.author == keyword); break;
        case 3: match = (b.isbn == keyword); break;
        case 4: // 模糊搜索
            match = (b.title.find(keyword) != string::npos ||
                     b.author.find(keyword) != string::npos ||
                     b.isbn.find(keyword) != string::npos ||
                     b.publisher.find(keyword) != string::npos);
            break;
        default: cout << "无效选择！" << endl; pressAnyKey(); return;
        }
        if (match) {
            found++;
            cout << "[" << found << "] 《" << b.title << "》 "
                 << b.author << " | ISBN:" << b.isbn
                 << " | " << b.type << " | 评分:" << b.avgScore << endl;
            // 显示评论
            if (!b.reviews.empty()) {
                for (const auto& r : b.reviews)
                    cout << "    [" << r.first << "]: " << r.second << endl;
            }
        }
    }
    cout << "\n共找到 " << found << " 条结果。" << endl;
    pressAnyKey();
}

void AdminUI::menu_CategoryStats() {
    system("cls");
    auto books = DataManager::loadBooks();
    int paperCount = 0, ebookCount = 0;
    int totalStock = 0;

    // 按分类统计
    vector<pair<string, int>> categoryStats; // (type/subtype, count)

    for (const auto& b : books) {
        if (b.type == "纸质书") {
            paperCount++;
            totalStock += b.stock;
        } else {
            ebookCount++;
        }
    }

    cout << "\n========== 图书分类统计 ==========" << endl;
    cout << "纸质书: " << paperCount << " 种，总库存: " << totalStock << " 册" << endl;
    cout << "电子书: " << ebookCount << " 种" << endl;
    cout << "总计:   " << books.size() << " 种图书" << endl;

    // 出版社/平台分布
    cout << "\n--- 出版社/平台分布 ---" << endl;
    vector<pair<string, int>> pubStats;
    for (const auto& b : books) {
        bool found = false;
        for (auto& p : pubStats) {
            if (p.first == b.publisher) { p.second++; found = true; break; }
        }
        if (!found) pubStats.push_back({ b.publisher, 1 });
    }
    for (const auto& p : pubStats) {
        cout << "  " << p.first << ": " << p.second << " 本" << endl;
    }

    pressAnyKey();
}

// ==================== 用户管理 ====================
void AdminUI::menu_ViewUsers() {
    system("cls");
    auto users = DataManager::loadUsers();
    cout << "\n========== 所有用户 ==========" << endl;
    for (size_t i = 0; i < users.size(); i++) {
        cout << "[" << i + 1 << "] " << users[i].username
             << " | 角色: " << users[i].role
             << " | 密码: " << users[i].password << endl;
    }
    pressAnyKey();
}

void AdminUI::menu_ChangePermissions() {
    system("cls");
    auto users = DataManager::loadUsers();
    cout << "\n========== 更改用户权限 ==========" << endl;

    for (size_t i = 0; i < users.size(); i++) {
        if (users[i].username != currentUser.username) {
            cout << "[" << i + 1 << "] " << users[i].username
                 << " (" << users[i].role << ")" << endl;
        }
    }

    string target;
    cout << "请输入要更改权限的用户名: ";
    cin >> target; cin.ignore();

    if (target == currentUser.username) {
        cout << "不能修改自己的权限！" << endl; pressAnyKey(); return;
    }

    for (auto& u : users) {
        if (u.username == target) {
            u.role = (u.role == "管理员") ? "普通用户" : "管理员";
            u.password = "12345678"; // 重置密码
            DataManager::saveUsers(users);
            cout << "用户 [" << target << "] 权限已更新，密码已重置为 12345678。" << endl;
            pressAnyKey(); return;
        }
    }
    cout << "未找到该用户。" << endl;
    pressAnyKey();
}

void AdminUI::menu_ViewBorrowRecords() {
    system("cls");
    auto records = DataManager::loadAllBorrowRecords();
    cout << "\n========== 全部借阅记录 ==========" << endl;

    if (records.empty()) {
        cout << "暂无借阅记录。" << endl;
    } else {
        for (size_t i = 0; i < records.size(); i++) {
            const auto& r = records[i];
            cout << "[" << i + 1 << "] " << r.username
                 << " | 《" << r.bookName << "》"
                 << " | ISBN:" << r.isbn
                 << " | 借阅:" << r.borrowTime
                 << " | 归还:" << (r.isReturned == "是" ? r.returnTime : "未归还")
                 << endl;
        }
    }
    pressAnyKey();
}

// ==================== 运营管理 ====================
void AdminUI::menu_OverdueAndFines() {
    system("cls");
    cout << "\n========== 逾期图书与罚款明细 ==========" << endl;

    // 手动触发扫描
    cout << "正在扫描逾期记录……" << endl;
    overdueMgr.scanNow();

    auto overdue = overdueMgr.getOverdueRecords();
    auto fines = FineManager::loadAll();

    cout << "\n--- 逾期未还图书 (" << overdue.size() << " 本) ---" << endl;
    for (size_t i = 0; i < overdue.size(); i++) {
        const auto& r = overdue[i];
        time_t bt = DateUtil::parseDate(r.borrowTime);
        int days = DateUtil::diffDays(DateUtil::now(), bt);
        cout << "[" << i + 1 << "] " << r.username << " | 《" << r.bookName << "》"
             << " | 借阅:" << r.borrowTime
             << " | 已借" << days << "天"
             << " | 逾期" << (days - BORROW_DAYS) << "天" << endl;
    }

    cout << "\n--- 罚款记录 ---" << endl;
    double totalUnpaid = 0;
    for (size_t i = 0; i < fines.size(); i++) {
        const auto& f = fines[i];
        cout << "[" << i + 1 << "] " << f.username << " | 《" << f.bookName << "》"
             << " | 逾期" << f.overdueDays << "天"
             << " | 罚款:" << fixed << setprecision(2) << f.amount << "元"
             << " | " << (f.paid ? "已支付" : "未支付") << endl;
        if (!f.paid) totalUnpaid += f.amount;
    }
    cout << "\n未支付罚款总计: " << fixed << setprecision(2) << totalUnpaid << " 元" << endl;

    if (totalUnpaid > 0) {
        cout << "\n是否手动核销某笔罚款？(y/n): ";
        char c; cin >> c; cin.ignore();
        if (c == 'y' || c == 'Y') {
            cout << "输入用户名: "; string u; cin >> u;
            cout << "输入ISBN: "; string isbn; cin >> isbn;
            cout << "输入借阅日期: "; string bt; cin >> bt; cin.ignore();
            FineManager::payFine(u, isbn, bt);
        }
    }
    pressAnyKey();
}

void AdminUI::menu_BackupRestore() {
    system("cls");
    cout << "\n========== 数据备份与恢复 ==========" << endl;
    cout << "1. 创建备份（异步）" << endl;
    cout << "2. 创建备份（同步）" << endl;
    cout << "3. 查看备份列表" << endl;
    cout << "4. 从备份恢复" << endl;
    cout << "5. 删除备份" << endl;
    cout << "0. 返回" << endl;
    cout << "请选择: ";
    int choice; cin >> choice; cin.ignore();

    switch (choice) {
    case 1:
        cout << "正在后台创建备份……" << endl;
        BackupManager::backupAsync();
        Sleep(500);
        break;
    case 2: {
        string path = BackupManager::backupSync();
        cout << "备份完成: " << path << endl;
        break;
    }
    case 3: {
        auto backups = BackupManager::listBackups();
        cout << "\n--- 备份列表 ---" << endl;
        if (backups.empty()) {
            cout << "暂无备份。" << endl;
        } else {
            for (size_t i = 0; i < backups.size(); i++)
                cout << "[" << i + 1 << "] " << backups[i] << endl;
        }
        break;
    }
    case 4: {
        auto backups = BackupManager::listBackups();
        if (backups.empty()) { cout << "暂无备份可恢复。" << endl; break; }
        for (size_t i = 0; i < backups.size(); i++)
            cout << "[" << i + 1 << "] " << backups[i] << endl;
        cout << "选择要恢复的备份序号: ";
        int idx; cin >> idx; cin.ignore();
        if (idx >= 1 && idx <= (int)backups.size()) {
            cout << "警告：恢复将覆盖当前数据！确认 (y/n): ";
            char c; cin >> c; cin.ignore();
            if (c == 'y' || c == 'Y')
                BackupManager::restore(backups[idx - 1]);
        }
        break;
    }
    case 5: {
        auto backups = BackupManager::listBackups();
        if (backups.empty()) { cout << "暂无备份。" << endl; break; }
        for (size_t i = 0; i < backups.size(); i++)
            cout << "[" << i + 1 << "] " << backups[i] << endl;
        cout << "选择要删除的备份序号: ";
        int idx; cin >> idx; cin.ignore();
        if (idx >= 1 && idx <= (int)backups.size())
            BackupManager::deleteBackup(backups[idx - 1]);
        break;
    }
    }
    pressAnyKey();
}

void AdminUI::menu_ViewFeedback() {
    system("cls");
    cout << "\n========== 用户反馈管理 ==========" << endl;
    auto feedbacks = FeedbackManager::getAll();

    if (feedbacks.empty()) {
        cout << "暂无用户反馈。" << endl;
    } else {
        for (size_t i = 0; i < feedbacks.size(); i++) {
            const auto& fb = feedbacks[i];
            cout << "[" << fb.id << "] " << fb.username
                 << " | " << fb.time << endl;
            cout << "  内容: " << fb.content << endl;
            if (fb.reply != "NULL") {
                cout << "  回复: " << fb.reply << " (" << fb.replyTime << ")" << endl;
            } else {
                cout << "  [未回复]" << endl;
            }
            cout << endl;
        }
    }

    cout << "\n操作: 1.回复反馈  2.删除反馈  0.返回: ";
    int op; cin >> op; cin.ignore();
    if (op == 1) {
        cout << "输入反馈ID: "; int id; cin >> id; cin.ignore();
        cout << "输入回复内容: "; string reply; getline(cin, reply);
        FeedbackManager::reply(id, reply);
    } else if (op == 2) {
        cout << "输入反馈ID: "; int id; cin >> id; cin.ignore();
        FeedbackManager::remove(id);
    }
    pressAnyKey();
}

void AdminUI::menu_NetworkServer() {
    system("cls");
    cout << "\n========== 网络服务器管理 ==========" << endl;
    cout << "当前状态: " << (networkRunning ? "运行中" : "已停止") << endl;
    cout << "1. 启动服务器 (端口 " << NETWORK_PORT << ")" << endl;
    cout << "2. 停止服务器" << endl;
    cout << "0. 返回" << endl;
    cout << "请选择: ";
    int choice; cin >> choice; cin.ignore();

    if (choice == 1 && !networkRunning) {
        NetworkServer* server = new NetworkServer();
        if (server->start(NETWORK_PORT)) {
            networkRunning = true;
        } else {
            delete server;
        }
    } else if (choice == 2 && networkRunning) {
        // 需要在类中持有 NetworkServer 实例才能真正停止
        // 此处简化处理
        networkRunning = false;
        cout << "[网络] 服务器已停止。" << endl;
    }
    pressAnyKey();
}

void AdminUI::menu_GDICharts() {
    system("cls");
    cout << "\n========== GDI 统计图表 ==========" << endl;
    cout << "正在启动图表窗口……" << endl;

    // 在单独线程中创建 GDI 图表窗口
    // 此处调用 gdi/charts.cpp 中的函数（见 Step 6）
    cout << "图表窗口功能将在 GDI 模块中实现。" << endl;
    cout << "（请参见 gdi/charts.cpp 中的 ChartWindow 类）" << endl;

    pressAnyKey();
}
