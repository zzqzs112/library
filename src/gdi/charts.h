#pragma once
#define _HAS_STD_BYTE 0
#include <windows.h>
#include <gdiplus.h>
#include <string>
#include <vector>
using namespace Gdiplus;
using namespace std;

#pragma comment(lib, "gdiplus.lib")

// 统计数据
struct ChartData {
    vector<pair<string, int>> monthlyBorrow;    // 月度借阅量: (month, count)
    vector<pair<string, int>> monthlyFines;     // 月度罚款: (month, amount)
    vector<pair<string, int>> categoryCount;    // 分类统计: (category, count)
    int paperBooks = 0;
    int eBooks = 0;
};

class ChartWindow {
public:
    ChartWindow();
    ~ChartWindow();

    void loadData();  // 从 DataManager 加载统计数据
    void show();      // 创建窗口并绘制图表

    static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

private:
    ChartData data;
    HWND hWnd;

    void drawLineChart(Graphics& g, int left, int top, int width, int height,
        const vector<pair<string, int>>& series, const wstring& title,
        COLORREF lineColor);
    void drawPieChart(Graphics& g, int left, int top, int width, int height,
        const vector<pair<string, int>>& segments, const wstring& title);
    void drawBarChart(Graphics& g, int left, int top, int width, int height,
        const vector<pair<string, int>>& series, const wstring& title,
        COLORREF barColor);

    // 从 COLORREF 转换到 GDI+ Color
    static Color toGdiColor(COLORREF c);
};
