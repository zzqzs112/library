#pragma once
#include <vector>
#include <string>
#include "Book.h"
using namespace std;

class Library
{
public:
    vector<Book*> books;

    bool LibraryIsEmpty = true;

    Library();
    ~Library(); // 析构

    void display_Books();
    void Add_books();
    void deleteBooks();
    void modifyBooks();
    void searchBooks();

    void loadlibrary();
    void save_library();

private:
    string getNextstr(string& line, size_t& pos);
};
