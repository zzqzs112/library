#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _HAS_STD_BYTE 0
#include "User.h"
#include <iostream>
#include <iomanip>
#include <fstream>
#include <windows.h>
using namespace std;

UserUI::UserUI(const UserInfo& userInfo) : currentUser(userInfo) {}

void UserUI::pressAnyKey() {
    cout << "\n按任意键返回菜单……" << endl;
    cin.ignore(10000, '\n');
    cin.get();
}

void UserUI::checkOverdueOnLogin() {
    // 检查当前用户的逾期情况
    auto records = DataManager::loadBorrowRecords(currentUser.username);
    time_t now = DateUtil::now();
    vector<BorrowRecord> overdueItems;

    for (const auto& r : records) {
        if (r.isReturned == "是") continue;
        time_t bt = DateUtil::parseDate(r.borrowTime);
        int days = DateUtil::diffDays(now, bt);
        if (days > BORROW_DAYS) {
            overdueItems.push_back(r);
        }
    }

    if (!overdueItems.empty()) {
        cout << "\n⚠ =============================================" << endl;
        cout << "  您有 " << overdueItems.size() << " 本书逾期未还！" << endl;
        cout << "==============================================" << endl;
        for (const auto& r : overdueItems) {
            time_t bt = DateUtil::parseDate(r.borrowTime);
            int days = DateUtil::diffDays(now, bt);
            int overdue = days - BORROW_DAYS;
            double fine = overdue * FINE_PER_DAY;
            cout << "  《" << r.bookName << "》 已借" << days
                 << "天 (逾期" << overdue << "天) 罚款: "
                 << fixed << setprecision(2) << fine << "元" << endl;
        }
        cout << "  请尽快归还以避免更多罚款！" << endl;
        cout << "============================================\n" << endl;
        Sleep(3000);
    }
}

void UserUI::show() {
    // 登录时检查逾期
    checkOverdueOnLogin();

    int choice;
    do {
        cout << "\n==============================================" << endl;
        cout << "       图书管理系统 — 用户界面" << endl;
        cout << "       欢迎, " << currentUser.username << "!" << endl;
        cout << "==============================================" << endl;
        cout << "  [图书服务]" << endl;
        cout << "  1. 查看所有书籍" << endl;
        cout << "  2. 搜索书籍" << endl;
        cout << "  3. 分类浏览" << endl;
        cout << "  4. 借阅书籍" << endl;
        cout << "  5. 归还书籍" << endl;
        cout << "  [个人中心]" << endl;
        cout << "  6. 借阅历史" << endl;
        cout << "  7. 给书籍评论" << endl;
        cout << "  8. 给书籍评分" << endl;
        cout << "  [其他]" << endl;
        cout << "  9. 我的罚款" << endl;
        cout << " 10. 提交反馈建议" << endl;
        cout << " 11. 我的反馈" << endl;
        cout << " 12. 修改个人信息" << endl;
        cout << "  0. 退出登录" << endl;
        cout << "==============================================" << endl;
        cout << "请选择操作: ";
        cin >> choice;
        cin.ignore();

        switch (choice) {
        case 1:  menu_ViewBooks(); break;
        case 2:  menu_SearchBooks(); break;
        case 3:  menu_BrowseByCategory(); break;
        case 4:  menu_BorrowBook(); break;
        case 5:  menu_ReturnBook(); break;
        case 6:  menu_BorrowHistory(); break;
        case 7:  menu_ReviewBook(); break;
        case 8:  menu_RateBook(); break;
        case 9:  menu_MyFines(); break;
        case 10: menu_SubmitFeedback(); break;
        case 11: menu_MyFeedback(); break;
        case 12: menu_EditProfile(); break;
        case 0:
            system("cls");
            cout << "退出成功，再见！" << endl;
            break;
        default:
            cout << "无效选择！" << endl;
            Sleep(1000);
        }
    } while (choice != 0);
}

// ==================== 图书服务 ====================
void UserUI::menu_ViewBooks() {
    system("cls");
    auto books = DataManager::loadBooks();
    cout << "\n========== 所有书籍 ==========" << endl;
    if (books.empty()) {
        cout << "图书馆暂无书籍。" << endl;
    } else {
        for (size_t i = 0; i < books.size(); i++) {
            const auto& b = books[i];
            cout << "[" << i + 1 << "] 《" << b.title << "》 "
                 << b.author << " | " << b.type
                 << " | 评分:" << fixed << setprecision(1) << b.avgScore;
            if (b.type == "纸质书")
                cout << " | 库存:" << b.stock << " | 位置:" << b.extra;
            else
                cout << " | 平台:" << b.publisher;
            cout << endl;
        }
    }
    pressAnyKey();
}

void UserUI::menu_SearchBooks() {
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
        case 4:
            match = (b.title.find(keyword) != string::npos ||
                     b.author.find(keyword) != string::npos ||
                     b.isbn.find(keyword) != string::npos);
            break;
        default: cout << "无效选择！" << endl; pressAnyKey(); return;
        }
        if (match) {
            found++;
            cout << "[" << found << "] 《" << b.title << "》 "
                 << b.author << " | ISBN:" << b.isbn
                 << " | " << b.type << " | 评分:" << b.avgScore << endl;
        }
    }
    cout << "共找到 " << found << " 条结果。" << endl;
    pressAnyKey();
}

void UserUI::menu_BrowseByCategory() {
    system("cls");
    auto books = DataManager::loadBooks();
    cout << "\n========== 分类浏览 ==========" << endl;
    cout << "1. 纸质书 (";

    int paperCount = 0, ebookCount = 0;
    for (const auto& b : books) {
        if (b.type == "纸质书") paperCount++;
        else ebookCount++;
    }
    cout << paperCount << " 本)" << endl;
    cout << "2. 电子书 (" << ebookCount << " 本)" << endl;
    cout << "3. 按出版社/平台浏览" << endl;
    cout << "请选择: ";
    int choice; cin >> choice; cin.ignore();

    if (choice == 1 || choice == 2) {
        string targetType = (choice == 1) ? "纸质书" : "电子书";
        int idx = 0;
        for (const auto& b : books) {
            if (b.type == targetType) {
                cout << "[" << ++idx << "] 《" << b.title << "》 "
                     << b.author << " | ";
                if (b.type == "纸质书")
                    cout << "库存:" << b.stock << " | 位置:" << b.extra;
                else
                    cout << "平台:" << b.publisher << " | 格式:" << b.extra;
                cout << " | 评分:" << b.avgScore << endl;
            }
        }
    } else if (choice == 3) {
        // 按出版社/平台分组
        vector<pair<string, vector<BookInfo>>> groups;
        for (const auto& b : books) {
            bool found = false;
            for (auto& g : groups) {
                if (g.first == b.publisher) { g.second.push_back(b); found = true; break; }
            }
            if (!found) groups.push_back({ b.publisher, {b} });
        }
        for (size_t i = 0; i < groups.size(); i++) {
            cout << "\n--- " << groups[i].first << " (" << groups[i].second.size() << "本) ---" << endl;
            for (const auto& b : groups[i].second) {
                cout << "  《" << b.title << "》 " << b.author << endl;
            }
        }
    }
    pressAnyKey();
}

void UserUI::menu_BorrowBook() {
    system("cls");
    // 检查借阅数量限制
    auto records = DataManager::loadBorrowRecords(currentUser.username);
    int activeBorrows = 0;
    for (const auto& r : records) {
        if (r.isReturned == "否") activeBorrows++;
    }
    if (activeBorrows >= BORROW_LIMIT) {
        cout << "您已达到借阅上限（" << BORROW_LIMIT << "本），请先归还再借阅。" << endl;
        pressAnyKey(); return;
    }

    cout << "\n========== 借阅书籍 ==========" << endl;
    cout << "请输入书名: ";
    string keyword; getline(cin, keyword);

    auto books = DataManager::loadBooks();
    vector<BookInfo*> matches;
    for (auto& b : books) {
        if (b.title == keyword) matches.push_back(&b);
    }

    if (matches.empty()) {
        cout << "未找到相关书籍。" << endl; pressAnyKey(); return;
    }

    cout << "找到以下匹配书籍:" << endl;
    for (size_t i = 0; i < matches.size(); i++) {
        cout << "[" << i + 1 << "] 《" << matches[i]->title << "》 "
             << matches[i]->author << " | ISBN:" << matches[i]->isbn
             << " | " << matches[i]->type;
        if (matches[i]->type == "纸质书")
            cout << " | 库存:" << matches[i]->stock;
        cout << endl;
    }

    cout << "选择要借阅的序号 (0=取消): ";
    int idx; cin >> idx; cin.ignore();
    if (idx < 1 || idx >(int)matches.size()) return;

    BookInfo* selected = matches[idx - 1];

    // 纸质书检查库存
    if (selected->type == "纸质书") {
        if (selected->stock <= 0) {
            cout << "该纸质书库存不足！" << endl; pressAnyKey(); return;
        }
        // 减库存
        for (auto& b : books) {
            if (b.isbn == selected->isbn) { b.stock--; break; }
        }
    }

    // 添加借阅记录
    BorrowRecord record;
    record.operation = "borrow";
    record.bookName = selected->title;
    record.isbn = selected->isbn;
    record.borrowTime = DateUtil::nowStr();
    record.isReturned = "否";
    record.returnTime = "NULL";
    record.username = currentUser.username;

    DataManager::appendBorrowRecord(currentUser.username, record);
    DataManager::saveBooks(books);

    cout << "借阅《" << selected->title << "》成功！" << endl;
    cout << "借阅期限: " << BORROW_DAYS << " 天 | 逾期罚款: "
         << fixed << setprecision(1) << FINE_PER_DAY << " 元/天" << endl;
    pressAnyKey();
}

void UserUI::menu_ReturnBook() {
    system("cls");
    auto records = DataManager::loadBorrowRecords(currentUser.username);

    // 筛选未归还的
    vector<BorrowRecord*> active;
    for (auto& r : records) {
        if (r.isReturned == "否") active.push_back(&r);
    }

    if (active.empty()) {
        cout << "您没有未归还的书籍。" << endl; pressAnyKey(); return;
    }

    cout << "\n========== 归还书籍 ==========" << endl;
    cout << "您当前未归还的书籍:" << endl;
    for (size_t i = 0; i < active.size(); i++) {
        time_t bt = DateUtil::parseDate(active[i]->borrowTime);
        int days = DateUtil::diffDays(DateUtil::now(), bt);
        cout << "[" << i + 1 << "] 《" << active[i]->bookName << "》"
             << " | 借阅:" << active[i]->borrowTime
             << " | 已借" << days << "天";
        if (days > BORROW_DAYS) {
            cout << " | ⚠逾期" << (days - BORROW_DAYS) << "天"
                 << " | 罚款:" << (days - BORROW_DAYS)*FINE_PER_DAY << "元";
        }
        cout << endl;
    }

    cout << "输入要归还的书籍 ISBN: ";
    string isbn; cin >> isbn; cin.ignore();

    bool found = false;
    for (auto& r : records) {
        if (r.isbn == isbn && r.isReturned == "否") {
            r.isReturned = "是";
            r.returnTime = DateUtil::nowStr();
            found = true;
            break;
        }
    }

    if (!found) {
        cout << "未找到匹配的借阅记录。" << endl; pressAnyKey(); return;
    }

    // 恢复库存
    auto books = DataManager::loadBooks();
    for (auto& b : books) {
        if (b.isbn == isbn && b.type == "纸质书") { b.stock++; break; }
    }

    DataManager::saveBorrowRecords(currentUser.username, records);
    DataManager::saveBooks(books);

    cout << "归还成功！" << endl;
    pressAnyKey();
}

// ==================== 个人中心 ====================
void UserUI::menu_BorrowHistory() {
    system("cls");
    auto records = DataManager::loadBorrowRecords(currentUser.username);
    cout << "\n========== 借阅历史 ==========" << endl;
    if (records.empty()) {
        cout << "暂无借阅记录。" << endl;
    } else {
        for (size_t i = 0; i < records.size(); i++) {
            const auto& r = records[i];
            cout << "[" << i + 1 << "] 《" << r.bookName << "》"
                 << " | ISBN:" << r.isbn
                 << " | 借阅:" << r.borrowTime
                 << " | 状态:" << (r.isReturned == "是" ? "已归还(" + r.returnTime + ")" : "未归还")
                 << endl;
        }
    }
    pressAnyKey();
}

void UserUI::menu_ReviewBook() {
    system("cls");
    cout << "\n========== 评论书籍 ==========" << endl;
    cout << "请输入书名: ";
    string keyword; getline(cin, keyword);

    auto books = DataManager::loadBooks();
    vector<BookInfo*> matches;
    for (auto& b : books) {
        if (b.title == keyword) matches.push_back(&b);
    }

    if (matches.empty()) { cout << "未找到相关书籍。" << endl; pressAnyKey(); return; }

    for (size_t i = 0; i < matches.size(); i++)
        cout << "[" << i + 1 << "] 《" << matches[i]->title << "》 "
             << matches[i]->author << " | ISBN:" << matches[i]->isbn << endl;

    cout << "选择序号: "; int idx; cin >> idx; cin.ignore();
    if (idx < 1 || idx >(int)matches.size()) return;

    cout << "请输入评论: ";
    string content; getline(cin, content);

    for (auto& b : books) {
        if (b.isbn == matches[idx - 1]->isbn) {
            b.reviews.push_back({ currentUser.username, content });
            break;
        }
    }
    DataManager::saveBooks(books);
    cout << "评论发布成功！" << endl;
    pressAnyKey();
}

void UserUI::menu_RateBook() {
    system("cls");
    cout << "\n========== 评分书籍 ==========" << endl;
    cout << "请输入书名: ";
    string keyword; getline(cin, keyword);

    auto books = DataManager::loadBooks();
    vector<BookInfo*> matches;
    for (auto& b : books) {
        if (b.title == keyword) matches.push_back(&b);
    }

    if (matches.empty()) { cout << "未找到相关书籍。" << endl; pressAnyKey(); return; }

    for (size_t i = 0; i < matches.size(); i++)
        cout << "[" << i + 1 << "] 《" << matches[i]->title << "》"
             << " | 当前评分:" << matches[i]->avgScore << endl;

    cout << "选择序号: "; int idx; cin >> idx; cin.ignore();
    if (idx < 1 || idx >(int)matches.size()) return;

    cout << "请输入评分 (1.0~5.0): ";
    double rating; cin >> rating; cin.ignore();
    if (rating < 1.0 || rating > 5.0) {
        cout << "评分范围无效！" << endl; pressAnyKey(); return;
    }

    for (auto& b : books) {
        if (b.isbn == matches[idx - 1]->isbn) {
            b.avgScore = (b.avgScore + rating) / 2.0;
            break;
        }
    }
    DataManager::saveBooks(books);
    cout << "评分成功！" << endl;
    pressAnyKey();
}

// ==================== 其他 ====================
void UserUI::menu_MyFines() {
    system("cls");
    cout << "\n========== 我的罚款 ==========" << endl;
    auto fines = FineManager::getUserFines(currentUser.username);

    if (fines.empty()) {
        cout << "暂无罚款记录。" << endl;
    } else {
        double unpaid = 0;
        for (size_t i = 0; i < fines.size(); i++) {
            const auto& f = fines[i];
            cout << "[" << i + 1 << "] 《" << f.bookName << "》"
                 << " | 逾期:" << f.overdueDays << "天"
                 << " | 金额:" << fixed << setprecision(2) << f.amount << "元"
                 << " | " << (f.paid ? "已支付(" + f.paidTime + ")" : "未支付")
                 << endl;
            if (!f.paid) unpaid += f.amount;
        }
        cout << "\n未支付合计: " << fixed << setprecision(2) << unpaid << " 元" << endl;

        if (unpaid > 0) {
            cout << "是否支付罚款？(y/n): ";
            char c; cin >> c; cin.ignore();
            if (c == 'y' || c == 'Y') {
                // 列出未支付的让用户选择
                for (size_t i = 0; i < fines.size(); i++) {
                    if (!fines[i].paid) {
                        cout << "支付 [" << fines[i].bookName
                             << "] 罚款 " << fines[i].amount << "元 (y/n): ";
                        char pay; cin >> pay; cin.ignore();
                        if (pay == 'y' || pay == 'Y') {
                            FineManager::payFine(currentUser.username,
                                fines[i].isbn, fines[i].borrowTime);
                        }
                    }
                }
            }
        }
    }
    pressAnyKey();
}

void UserUI::menu_SubmitFeedback() {
    system("cls");
    cout << "\n========== 提交反馈建议 ==========" << endl;
    cout << "请输入你的反馈或建议: " << endl;
    string content; getline(cin, content);

    if (content.empty()) {
        cout << "内容不能为空！" << endl; pressAnyKey(); return;
    }

    FeedbackManager::submit(currentUser.username, content);
    pressAnyKey();
}

void UserUI::menu_MyFeedback() {
    system("cls");
    cout << "\n========== 我的反馈 ==========" << endl;
    auto feedbacks = FeedbackManager::getByUser(currentUser.username);

    if (feedbacks.empty()) {
        cout << "您还没有提交过反馈。" << endl;
    } else {
        for (const auto& fb : feedbacks) {
            cout << "[" << fb.id << "] " << fb.time << endl;
            cout << "  内容: " << fb.content << endl;
            if (fb.reply != "NULL") {
                cout << "  管理员回复: " << fb.reply << " (" << fb.replyTime << ")" << endl;
            } else {
                cout << "  [等待回复]" << endl;
            }
            cout << endl;
        }
    }
    pressAnyKey();
}

void UserUI::menu_EditProfile() {
    system("cls");
    cout << "\n========== 修改个人信息 ==========" << endl;
    cout << "当前用户: " << currentUser.username << endl;
    cout << "1. 修改密码" << endl;
    cout << "0. 返回" << endl;
    cout << "请选择: ";
    int choice; cin >> choice; cin.ignore();

    if (choice == 1) {
        cout << "新密码: ";
        string newPwd; cin >> newPwd; cin.ignore();

        auto users = DataManager::loadUsers();
        for (auto& u : users) {
            if (u.username == currentUser.username) {
                u.password = newPwd;
                currentUser.password = newPwd;
                break;
            }
        }
        DataManager::saveUsers(users);
        cout << "密码修改成功！" << endl;
    }
    pressAnyKey();
}
