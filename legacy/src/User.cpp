#include "../include/User.h"
#include <Windows.h>
using namespace std;

User::User(string u, string p, string r) : username(u), password(p), role(r) {}

string User::getusername() { return username; }
string User::getrole() { return role; }
bool User::checkPassword(string p) { return password == p; }
