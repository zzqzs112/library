#define _HAS_STD_BYTE 0
#include "api_routes.h"
#include "../data/data.h"
#include "../business/system.h"
#include <algorithm>
#include <map>
#include <iomanip>
#include <sstream>
using namespace std;

// ====== 辅助函数 ======
static string urlDecode(const string& s) {
    string result;
    for (size_t i = 0; i < s.size(); i++) {
        if (s[i] == '%' && i + 2 < s.size()) {
            char hex[3] = { s[i + 1], s[i + 2], 0 };
            result += (char)strtol(hex, NULL, 16);
            i += 2;
        } else if (s[i] == '+') {
            result += ' ';
        } else {
            result += s[i];
        }
    }
    return result;
}

// 解析 queryString: key1=val1&key2=val2  -> map
static map<string, string> parseParams(const string& input) {
    map<string, string> params;
    size_t delimPos = input.find('|');
    string qs = (delimPos != string::npos) ? input.substr(0, delimPos) : input;
    size_t start = 0;
    while (start < qs.size()) {
        size_t eq = qs.find('=', start);
        size_t amp = qs.find('&', start);
        if (eq == string::npos) break;
        string key = qs.substr(start, eq - start);
        string val = (amp == string::npos) ? qs.substr(eq + 1) : qs.substr(eq + 1, amp - eq - 1);
        params[urlDecode(key)] = urlDecode(val);
        start = (amp == string::npos) ? qs.size() : amp + 1;
    }
    return params;
}

static string buildJSONBooks(const vector<BookInfo>& books) {
    string json = "[";
    for (size_t i = 0; i < books.size(); i++) {
        const auto& b = books[i];
        if (i > 0) json += ",";
        json += "{";
        json += "\"title\":\"" + JSON::encode(b.title) + "\"";
        json += ",\"author\":\"" + JSON::encode(b.author) + "\"";
        json += ",\"isbn\":\"" + JSON::encode(b.isbn) + "\"";
        json += ",\"type\":\"" + JSON::encode(b.type) + "\"";
        json += ",\"publisher\":\"" + JSON::encode(b.publisher) + "\"";
        json += ",\"extra\":\"" + JSON::encode(b.extra) + "\"";
        json += ",\"stock\":" + to_string(b.stock);
        json += ",\"pubDate\":\"" + JSON::encode(b.pubDate) + "\"";
        json += ",\"addDate\":\"" + JSON::encode(b.addDate) + "\"";
        json += ",\"avgScore\":" + to_string(b.avgScore);
        json += ",\"reviewCount\":" + to_string(b.reviews.size());
        json += "}";
    }
    json += "]";
    return json;
}

static string buildJSONRecords(const vector<BorrowRecord>& records) {
    string json = "[";
    for (size_t i = 0; i < records.size(); i++) {
        const auto& r = records[i];
        if (i > 0) json += ",";
        json += "{";
        json += "\"bookName\":\"" + JSON::encode(r.bookName) + "\"";
        json += ",\"isbn\":\"" + JSON::encode(r.isbn) + "\"";
        json += ",\"borrowTime\":\"" + JSON::encode(r.borrowTime) + "\"";
        json += ",\"isReturned\":\"" + JSON::encode(r.isReturned) + "\"";
        json += ",\"returnTime\":\"" + JSON::encode(r.returnTime) + "\"";
        json += "}";
    }
    json += "]";
    return json;
}

static string buildJSONFines(const vector<FineRecord>& fines) {
    string json = "[";
    for (size_t i = 0; i < fines.size(); i++) {
        const auto& f = fines[i];
        if (i > 0) json += ",";
        json += "{";
        json += "\"bookName\":\"" + JSON::encode(f.bookName) + "\"";
        json += ",\"isbn\":\"" + JSON::encode(f.isbn) + "\"";
        json += ",\"borrowTime\":\"" + JSON::encode(f.borrowTime) + "\"";
        json += ",\"overdueDays\":" + to_string(f.overdueDays);
        json += ",\"amount\":" + to_string(f.amount);
        json += ",\"paid\":" + string(f.paid ? "true" : "false");
        json += ",\"paidTime\":\"" + JSON::encode(f.paidTime) + "\"";
        json += "}";
    }
    json += "]";
    return json;
}

static string buildJSONFeedback(const vector<Feedback>& list) {
    string json = "[";
    for (size_t i = 0; i < list.size(); i++) {
        const auto& fb = list[i];
        if (i > 0) json += ",";
        json += "{";
        json += "\"id\":" + to_string(fb.id);
        json += ",\"username\":\"" + JSON::encode(fb.username) + "\"";
        json += ",\"content\":\"" + JSON::encode(fb.content) + "\"";
        json += ",\"time\":\"" + JSON::encode(fb.time) + "\"";
        json += ",\"reply\":\"" + JSON::encode(fb.reply) + "\"";
        json += ",\"replyTime\":\"" + JSON::encode(fb.replyTime) + "\"";
        json += "}";
    }
    json += "]";
    return json;
}

// ====== 路由注册 ======
void setupApiRoutes(HttpServer& server) {
    // ============== 登录 ==============
    server.route("GET", "/api/login", [](const string& input) -> string {
        auto params = parseParams(input);
        string u = params["u"], p = params["p"];
        if (u.empty() || p.empty()) return JSON::error("参数缺失");

        auto users = DataManager::loadUsers();
        for (const auto& user : users) {
            if (user.username == u && user.password == p) {
                string json = "{";
                json += "\"success\":true";
                json += ",\"user\":\"" + JSON::encode(u) + "\"";
                json += ",\"role\":\"" + JSON::encode(user.role) + "\"";
                json += "}";
                return json;
            }
        }
        return JSON::error("用户名或密码错误");
    });

    // ============== 注册 ==============
    server.route("GET", "/api/register", [](const string& input) -> string {
        auto params = parseParams(input);
        string u = params["u"], p = params["p"];
        if (u.empty() || p.empty()) return JSON::error("参数缺失");

        auto users = DataManager::loadUsers();
        for (const auto& user : users) {
            if (user.username == u) return JSON::error("用户名已存在");
        }

        string role = users.empty() ? "管理员" : "普通用户";
        users.push_back({ u, p, role });
        DataManager::saveUsers(users);
        return "{\"success\":true,\"role\":\"" + role + "\"}";
    });

    // ============== 图书列表/搜索 ==============
    server.route("GET", "/api/books", [](const string& input) -> string {
        auto params = parseParams(input);
        string q = params["q"], type = params["type"];

        auto books = DataManager::loadBooks();
        vector<BookInfo> filtered;

        for (const auto& b : books) {
            if (!type.empty() && type != "all" && b.type != type) continue;
            if (!q.empty()) {
                if (b.title.find(q) == string::npos &&
                    b.author.find(q) == string::npos &&
                    b.isbn.find(q) == string::npos &&
                    b.publisher.find(q) == string::npos) continue;
            }
            filtered.push_back(b);
        }

        return "{\"success\":true,\"data\":" + buildJSONBooks(filtered) + ",\"total\":" + to_string(filtered.size()) + "}";
    });

    // ============== 添加图书 ==============
    server.route("GET", "/api/books/add", [](const string& input) -> string {
        auto params = parseParams(input);
        if (params["title"].empty() || params["author"].empty() || params["isbn"].empty())
            return JSON::error("必填字段缺失");

        auto books = DataManager::loadBooks();
        for (const auto& b : books)
            if (b.isbn == params["isbn"]) return JSON::error("ISBN 已存在");

        BookInfo book;
        book.title = params["title"];
        book.author = params["author"];
        book.isbn = params["isbn"];
        book.type = params["type"].empty() ? "纸质书" : params["type"];
        book.publisher = params["publisher"];
        book.extra = params["extra"];
        book.stock = params["stock"].empty() ? (book.type == "纸质书" ? 1 : 0) : stoi(params["stock"]);
        book.pubDate = params["pubDate"].empty() ? DateUtil::nowStr() : params["pubDate"];
        book.addDate = DateUtil::nowStr();
        book.avgScore = 0.0;

        books.push_back(book);
        DataManager::saveBooks(books);
        return "{\"success\":true}";
    });

    // ============== 编辑图书 ==============
    server.route("GET", "/api/books/edit", [](const string& input) -> string {
        auto params = parseParams(input);
        string isbn = params["isbn"];
        if (isbn.empty()) return JSON::error("ISBN 缺失");

        auto books = DataManager::loadBooks();
        bool found = false;
        for (auto& b : books) {
            if (b.isbn == isbn) {
                if (!params["title"].empty()) b.title = params["title"];
                if (!params["author"].empty()) b.author = params["author"];
                if (!params["type"].empty()) b.type = params["type"];
                if (!params["publisher"].empty()) b.publisher = params["publisher"];
                if (!params["extra"].empty()) b.extra = params["extra"];
                if (!params["stock"].empty()) b.stock = stoi(params["stock"]);
                if (!params["pubDate"].empty()) b.pubDate = params["pubDate"];
                found = true;
                break;
            }
        }
        if (!found) return JSON::error("未找到该图书");
        DataManager::saveBooks(books);
        return "{\"success\":true}";
    });

    // ============== 删除图书 ==============
    server.route("GET", "/api/books/delete", [](const string& input) -> string {
        auto params = parseParams(input);
        string isbn = params["isbn"];
        if (isbn.empty()) return JSON::error("ISBN 缺失");

        auto books = DataManager::loadBooks();
        auto it = remove_if(books.begin(), books.end(), [&](const BookInfo& b) { return b.isbn == isbn; });
        if (it == books.end()) return JSON::error("未找到该图书");
        books.erase(it, books.end());
        DataManager::saveBooks(books);
        return "{\"success\":true}";
    });

    // ============== 借阅 ==============
    server.route("GET", "/api/borrow", [](const string& input) -> string {
        auto params = parseParams(input);
        string user = params["user"];
        string isbn = params["isbn"];

        if (!isbn.empty()) {
            // 执行借阅操作
            auto books = DataManager::loadBooks();
            bool found = false;
            for (auto& b : books) {
                if (b.isbn == isbn) {
                    if (b.type == "纸质书" && b.stock <= 0)
                        return JSON::error("库存不足");
                    if (b.type == "纸质书") b.stock--;
                    DataManager::saveBooks(books);

                    // 检查借阅数量限制
                    auto records = DataManager::loadBorrowRecords(user);
                    int active = 0;
                    for (const auto& r : records) if (r.isReturned == "否") active++;
                    if (active >= 5) {
                        // 恢复库存
                        if (b.type == "纸质书") b.stock++;
                        DataManager::saveBooks(books);
                        return JSON::error("已达借阅上限(5本)");
                    }

                    BorrowRecord rec = { "borrow", b.title, b.isbn, DateUtil::nowStr(), "否", "NULL", user };
                    DataManager::appendBorrowRecord(user, rec);
                    found = true;
                    break;
                }
            }
            if (!found) return JSON::error("未找到该图书");
            return "{\"success\":true}";
        }

        // 查询借阅记录
        auto records = DataManager::loadBorrowRecords(user);
        return "{\"success\":true,\"data\":" + buildJSONRecords(records) + "}";
    });

    // ============== 归还 ==============
    server.route("GET", "/api/return", [](const string& input) -> string {
        auto params = parseParams(input);
        string user = params["user"], isbn = params["isbn"];
        if (user.empty() || isbn.empty()) return JSON::error("参数缺失");

        auto records = DataManager::loadBorrowRecords(user);
        bool found = false;
        for (auto& r : records) {
            if (r.isbn == isbn && r.isReturned == "否") {
                r.isReturned = "是";
                r.returnTime = DateUtil::nowStr();
                found = true;
                break;
            }
        }
        if (!found) return JSON::error("未找到借阅记录");
        DataManager::saveBorrowRecords(user, records);

        // 恢复库存
        auto books = DataManager::loadBooks();
        for (auto& b : books) {
            if (b.isbn == isbn && b.type == "纸质书") { b.stock++; break; }
        }
        DataManager::saveBooks(books);

        return "{\"success\":true}";
    });

    // ============== 罚款 ==============
    server.route("GET", "/api/fines", [](const string& input) -> string {
        auto params = parseParams(input);
        string user = params["user"];
        auto allFines = FineManager::loadAll();
        auto allRecords = DataManager::loadAllBorrowRecords();
        time_t now = DateUtil::now();

        // 构建已支付的映射
        map<string, bool> paidMap;
        map<string, string> paidTimeMap;
        for (const auto& f : allFines) {
            if (f.paid) {
                string key = f.username + "|" + f.isbn + "|" + f.borrowTime;
                paidMap[key] = true;
                paidTimeMap[key] = f.paidTime;
            }
        }

        // 从借阅记录实时计算当前罚款
        vector<FineRecord> currentFines;
        for (const auto& r : allRecords) {
            if (r.isReturned == "否" || user.empty()) {
                // 未归还的书都显示
                time_t bt = DateUtil::parseDate(r.borrowTime);
                int daysDiff = DateUtil::diffDays(now, bt);
                string key = r.username + "|" + r.isbn + "|" + r.borrowTime;

                FineRecord fr;
                fr.username = r.username;
                fr.bookName = r.bookName;
                fr.isbn = r.isbn;
                fr.borrowTime = r.borrowTime;

                if (daysDiff > BORROW_DAYS) {
                    fr.overdueDays = daysDiff - BORROW_DAYS;
                    fr.amount = fr.overdueDays * FINE_PER_DAY;
                } else {
                    fr.overdueDays = 0;
                    fr.amount = 0;
                }

                // 已支付的从文件中读取
                if (paidMap[key]) {
                    fr.paid = true;
                    fr.paidTime = paidTimeMap[key];
                } else {
                    fr.paid = false;
                    fr.paidTime = "NULL";
                }
                currentFines.push_back(fr);
            }
        }

        // 过滤用户
        if (!user.empty()) {
            vector<FineRecord> filtered;
            for (const auto& f : currentFines) if (f.username == user) filtered.push_back(f);
            return "{\"success\":true,\"data\":" + buildJSONFines(filtered) + "}";
        }
        return "{\"success\":true,\"data\":" + buildJSONFines(currentFines) + "}";
    });

    server.route("GET", "/api/fines/pay", [](const string& input) -> string {
        auto params = parseParams(input);
        if (!FineManager::payFine(params["user"], params["isbn"], params["borrowTime"]))
            return JSON::error("支付失败");
        return "{\"success\":true}";
    });

    // ============== 反馈 ==============
    server.route("GET", "/api/feedback", [](const string& input) -> string {
        auto params = parseParams(input);
        string user = params["user"], content = params["content"];

        if (!content.empty()) {
            FeedbackManager::submit(user, content);
            return "{\"success\":true}";
        }

        if (!user.empty()) {
            return "{\"success\":true,\"data\":" + buildJSONFeedback(FeedbackManager::getByUser(user)) + "}";
        }
        return "{\"success\":true,\"data\":" + buildJSONFeedback(FeedbackManager::getAll()) + "}";
    });

    server.route("GET", "/api/feedback/reply", [](const string& input) -> string {
        auto params = parseParams(input);
        int id = stoi(params["id"]);
        string content = params["content"];
        if (!FeedbackManager::reply(id, content)) return JSON::error("回复失败");
        return "{\"success\":true}";
    });

    // ============== 用户管理 ==============
    server.route("GET", "/api/users", [](const string& input) -> string {
        auto users = DataManager::loadUsers();
        string json = "{\"success\":true,\"data\":[";
        for (size_t i = 0; i < users.size(); i++) {
            if (i > 0) json += ",";
            json += "{\"username\":\"" + JSON::encode(users[i].username) + "\"";
            json += ",\"password\":\"" + JSON::encode(users[i].password) + "\"";
            json += ",\"role\":\"" + JSON::encode(users[i].role) + "\"}";
        }
        json += "],\"count\":" + to_string(users.size()) + "}";
        return json;
    });

    server.route("GET", "/api/users/perm", [](const string& input) -> string {
        auto params = parseParams(input);
        string username = params["username"], role = params["role"];
        if (username.empty()) return JSON::error("参数缺失");
        auto users = DataManager::loadUsers();
        for (auto& u : users) {
            if (u.username == username) {
                u.role = role;
                u.password = "12345678";
                DataManager::saveUsers(users);
                return "{\"success\":true}";
            }
        }
        return JSON::error("未找到用户");
    });

    // ============== 统计 ==============
    server.route("GET", "/api/stats", [](const string& input) -> string {
        auto books = DataManager::loadBooks();
        auto records = DataManager::loadAllBorrowRecords();
        auto feedbacks = DataManager::loadFeedback();

        int paperBooks = 0, eBooks = 0, overdue = 0, activeBorrows = 0;
        double unpaidFines = 0;
        time_t now = DateUtil::now();

        for (const auto& b : books) {
            if (b.type == "纸质书") paperBooks++; else eBooks++;
        }

        // 实时计算罚款：从借阅记录直接算，无需等待扫描线程
        for (const auto& r : records) {
            if (r.isReturned == "否") {
                activeBorrows++;
                int daysDiff = DateUtil::diffDays(now, DateUtil::parseDate(r.borrowTime));
                if (daysDiff > BORROW_DAYS) {
                    overdue++;
                    int overdueDays = daysDiff - BORROW_DAYS;
                    unpaidFines += overdueDays * FINE_PER_DAY;
                }
            }
        }

        char fineBuf[32];
        sprintf_s(fineBuf, "%.2f", unpaidFines);

        string json = "{";
        json += "\"success\":true,\"data\":{";
        json += "\"totalBooks\":" + to_string(books.size());
        json += ",\"paperBooks\":" + to_string(paperBooks);
        json += ",\"eBooks\":" + to_string(eBooks);
        json += ",\"activeBorrows\":" + to_string(activeBorrows);
        json += ",\"overdue\":" + to_string(overdue);
        json += ",\"unpaidFines\":" + string(fineBuf);
        json += ",\"feedback\":" + to_string(feedbacks.size());
        json += "}}";
        return json;
    });

    // ============== 图表数据 ==============
    server.route("GET", "/api/stats/chart", [](const string& input) -> string {
        auto books = DataManager::loadBooks();
        auto records = DataManager::loadAllBorrowRecords();
        auto fines = FineManager::loadAll();

        int paper = 0, ebook = 0;
        for (const auto& b : books) {
            if (b.type == "纸质书") paper++; else ebook++;
        }

        // 月度借阅
        map<string, int> monthlyBorrow;
        for (const auto& r : records) {
            monthlyBorrow[DateUtil::yearMonth(DateUtil::parseDate(r.borrowTime))]++;
        }

        string json = "{\"success\":true,\"data\":{";
        json += "\"paperBooks\":" + to_string(paper);
        json += ",\"eBooks\":" + to_string(ebook);
        json += ",\"monthlyBorrow\":[";
        bool first = true;
        for (const auto& m : monthlyBorrow) {
            if (!first) json += ",";
            first = false;
            json += "[\"" + m.first + "\"," + to_string(m.second) + "]";
        }
        json += "]}}";
        return json;
    });

    // ============== 备份 ==============
    server.route("GET", "/api/backup", [](const string& input) -> string {
        string path = BackupManager::backupSync();
        return "{\"success\":true,\"path\":\"" + JSON::encode(path) + "\"}";
    });

    server.route("GET", "/api/backup/list", [](const string& input) -> string {
        auto backups = BackupManager::listBackups();
        string json = "{\"success\":true,\"data\":[";
        for (size_t i = 0; i < backups.size(); i++) {
            if (i > 0) json += ",";
            json += "\"" + JSON::encode(backups[i]) + "\"";
        }
        json += "]}";
        return json;
    });

    server.route("GET", "/api/backup/restore", [](const string& input) -> string {
        auto params = parseParams(input);
        if (!BackupManager::restore(params["path"]))
            return JSON::error("恢复失败");
        return "{\"success\":true}";
    });

    server.route("GET", "/api/backup/delete", [](const string& input) -> string {
        auto params = parseParams(input);
        BackupManager::deleteBackup(params["path"]);
        return "{\"success\":true}";
    });
}
