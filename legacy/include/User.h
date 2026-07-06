#pragma once
#include <string>
#include <vector>
#include <fstream>
using namespace std;

class Book;
class Library;

class User
{
protected:
    string username;
    string password;
    string role;

public:
    vector<Book*> BorrowRecord;
    User(string u, string p, string r);
    virtual ~User() {}

    string getusername();
    string getrole();
    bool checkPassword(string p);

    virtual void showMenu() = 0;
    virtual void SaveUsers(ofstream& ofs) = 0;
    virtual void DisplayInfo() = 0;
};
