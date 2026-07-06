#pragma once
#include "../include/common.h"
#include "../data/data.h"
#include "../business/system.h"
#include <string>
#include <vector>
using namespace std;

class UserUI {
public:
    UserUI(const UserInfo& userInfo);
    void show();  // 显示用户菜单（主循环）

private:
    UserInfo currentUser;

    // 菜单项
    void menu_ViewBooks();
    void menu_SearchBooks();
    void menu_BrowseByCategory();
    void menu_BorrowBook();
    void menu_ReturnBook();
    void menu_BorrowHistory();
    void menu_ReviewBook();
    void menu_RateBook();
    void menu_MyFines();
    void menu_SubmitFeedback();
    void menu_MyFeedback();
    void menu_EditProfile();
    void menu_OverdueReminder();  // 登录时自动调用

    // 辅助
    static void pressAnyKey();
    void checkOverdueOnLogin();
};
