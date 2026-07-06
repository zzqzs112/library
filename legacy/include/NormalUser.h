#pragma once
#include "User.h"
#include "Date.h"
#include <string>
#include <vector>
using namespace std;

class Library;
class Book;

class NormalUser : public User
{
public:
    class borrowAndreturn;

    Date date;
    vector<borrowAndreturn*> list; //借阅记录
    Library& l; 

    static string setborrow_filename(string username);

    NormalUser(string u, string p, Library& l);

    void showMenu() override;
    void SaveUsers(ofstream& ofs) override;
    void DisplayInfo() override;

    class borrowAndreturn
    {
    public:
        string operat;
        string name;
        string isbn;
        string time;
        string Isreturn;
        string returntime;

        borrowAndreturn(string o, string n, string i, string t, string isr, string rt);
    };

    bool bookIsfound(string keyword);
    void load_borrowrecord();
    void borrowBooks();
    void returnBooks();
    void display_borrowrecord();
    void write_reviews();
    void write_score();
    void edit_personal_information();
};
