#pragma once
#include "../include/common.h"
#include "../data/data.h"
#include "../business/system.h"
#include <string>
#include <vector>
using namespace std;

class AdminUI {
public:
    AdminUI(const UserInfo& userInfo);
    void show();  // 显示管理员菜单（主循环）

private:
    UserInfo currentUser;
    OverdueManager overdueMgr;
    bool networkRunning;

    // 菜单项
    void menu_ViewBooks();
    void menu_AddBook();
    void menu_DeleteBook();
    void menu_ModifyBook();
    void menu_SearchBooks();
    void menu_CategoryStats();
    void menu_ViewUsers();
    void menu_ChangePermissions();
    void menu_ViewBorrowRecords();
    void menu_OverdueAndFines();
    void menu_BackupRestore();
    void menu_ViewFeedback();
    void menu_NetworkServer();
    void menu_GDICharts();

    // 辅助
    static void pressAnyKey();
};
