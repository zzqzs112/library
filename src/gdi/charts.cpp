#define _HAS_STD_BYTE 0
#include "charts.h"
#include "../data/data.h"
#include <sstream>
#include <map>
using namespace Gdiplus;

ChartWindow::ChartWindow() : hWnd(NULL) {}

ChartWindow::~ChartWindow() {
    if (hWnd) DestroyWindow(hWnd);
}

Color ChartWindow::toGdiColor(COLORREF c) {
    return Color(GetRValue(c), GetGValue(c), GetBValue(c));
}

void ChartWindow::loadData() {
    auto books = DataManager::loadBooks();
    auto records = DataManager::loadAllBorrowRecords();
    auto fines = DataManager::loadFines();

    // 分类统计
    data.paperBooks = 0;
    data.eBooks = 0;
    for (const auto& b : books) {
        if (b.type == "纸质书") data.paperBooks++;
        else data.eBooks++;
    }

    data.categoryCount.push_back({ "纸质书", data.paperBooks });
    data.categoryCount.push_back({ "电子书", data.eBooks });

    // 月度借阅量
    map<string, int> monthBorrow;
    for (const auto& r : records) {
        time_t bt = DateUtil::parseDate(r.borrowTime);
        monthBorrow[DateUtil::yearMonth(bt)]++;
    }
    for (const auto& m : monthBorrow)
        data.monthlyBorrow.push_back(m);

    // 月度罚款
    map<string, int> monthFine;
    for (const auto& f : fines) {
        if (f.paid) {
            time_t pt = DateUtil::parseDate(f.paidTime);
            monthFine[DateUtil::yearMonth(pt)] += (int)(f.amount * 100); // 存储分为单位便于整数显示
        }
    }
    for (const auto& m : monthFine)
        data.monthlyFines.push_back(m);
}

void ChartWindow::show() {
    loadData();

    // 注册窗口类
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandle(NULL);
    wc.lpszClassName = "LibraryChartWindow";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassA(&wc);

    // 计算窗口尺寸
    int screenW = GetSystemMetrics(SM_CXSCREEN);
    int screenH = GetSystemMetrics(SM_CYSCREEN);
    int winW = 900, winH = 650;
    int x = (screenW - winW) / 2, y = (screenH - winH) / 2;

    hWnd = CreateWindowA("LibraryChartWindow", "图书管理系统 — 统计图表",
        WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX & ~WS_THICKFRAME,
        x, y, winW, winH, NULL, NULL, wc.hInstance, this);

    ShowWindow(hWnd, SW_SHOW);
    UpdateWindow(hWnd);

    // 消息循环
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
}

LRESULT CALLBACK ChartWindow::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    static ChartWindow* self = NULL;

    switch (msg) {
    case WM_CREATE: {
        CREATESTRUCT* cs = (CREATESTRUCT*)lParam;
        self = (ChartWindow*)cs->lpCreateParams;
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        RECT rect;
        GetClientRect(hWnd, &rect);
        int w = rect.right - rect.left;
        int h = rect.bottom - rect.top;

        // 双缓冲
        HDC memDC = CreateCompatibleDC(hdc);
        HBITMAP memBmp = CreateCompatibleBitmap(hdc, w, h);
        HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, memBmp);

        // 填充背景
        HBRUSH bgBrush = CreateSolidBrush(RGB(245, 245, 250));
        FillRect(memDC, &rect, bgBrush);
        DeleteObject(bgBrush);

        Graphics g(memDC);
        g.SetSmoothingMode(SmoothingModeAntiAlias);

        if (self) {
            int chartH = (h - 60) / 2;

            // 标题
            Font titleFont(L"Microsoft YaHei", 16, FontStyleBold);
            SolidBrush titleBrush(Color(40, 40, 80));
            wstring title = L"📚 图书管理系统数据统计";
            g.DrawString(title.c_str(), -1, &titleFont, PointF(20, 10), &titleBrush);

            // 折线图 — 借阅趋势
            self->drawLineChart(g, 20, 50, w - 40, chartH - 20,
                self->data.monthlyBorrow, L"月度借阅趋势", RGB(70, 130, 220));

            // 饼图 — 分类占比
            self->drawPieChart(g, 20, 50 + chartH, (w - 40) / 2 - 10, chartH - 20,
                self->data.categoryCount, L"图书分类占比");

            // 柱状图 — 罚款趋势
            self->drawBarChart(g, w / 2, 50 + chartH, w / 2 - 30, chartH - 20,
                self->data.monthlyFines, L"月度罚款统计(分)", RGB(220, 90, 90));
        }

        BitBlt(hdc, 0, 0, w, h, memDC, 0, 0, SRCCOPY);
        SelectObject(memDC, oldBmp);
        DeleteObject(memBmp);
        DeleteDC(memDC);
        EndPaint(hWnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}

void ChartWindow::drawLineChart(Graphics& g, int left, int top, int width, int height,
    const vector<pair<string, int>>& series, const wstring& title, COLORREF lineColor) {

    // 背景
    SolidBrush bgBrush(Color(255, 255, 255));
    Pen borderPen(Color(200, 200, 200));
    g.FillRectangle(&bgBrush, left, top, width, height);
    g.DrawRectangle(&borderPen, left, top, width, height);

    // 标题
    Font titleFont(L"Microsoft YaHei", 11, FontStyleBold);
    SolidBrush titleBrush(Color(60, 60, 60));
    g.DrawString(title.c_str(), -1, &titleFont, PointF(left + 10, top + 5), &titleBrush);

    if (series.empty()) {
        Font noDataFont(L"Microsoft YaHei", 10);
        SolidBrush grayBrush(Color(150, 150, 150));
        g.DrawString(L"暂无数据", -1, &noDataFont, PointF(left + width / 2 - 25, top + height / 2), &grayBrush);
        return;
    }

    int margin = 40;
    int plotLeft = left + margin + 20;
    int plotTop = top + 30;
    int plotW = width - margin - 30;
    int plotH = height - 60;

    // Y轴
    Pen axisPen(Color(180, 180, 180));
    g.DrawLine(&axisPen, plotLeft, plotTop, plotLeft, plotTop + plotH);
    g.DrawLine(&axisPen, plotLeft, plotTop + plotH, plotLeft + plotW, plotTop + plotH);

    // 找最大值
    int maxVal = 0;
    for (const auto& s : series) if (s.second > maxVal) maxVal = s.second;
    if (maxVal == 0) maxVal = 10;
    maxVal = (maxVal / 5 + 1) * 5;

    // 刻度标签
    Font labelFont(L"Microsoft YaHei", 8);
    SolidBrush labelBrush(Color(120, 120, 120));
    for (int i = 0; i <= 5; i++) {
        int y = plotTop + plotH - i * plotH / 5;
        wstring label = to_wstring(i * maxVal / 5);
        g.DrawString(label.c_str(), -1, &labelFont, PointF(plotLeft - 25, y - 8), &labelBrush);
        // 网格线
        Pen gridPen(Color(230, 230, 230));
        g.DrawLine(&gridPen, plotLeft, y, plotLeft + plotW, y);
    }

    // 数据点
    int n = (int)series.size();
    float stepX = (n > 1) ? (float)plotW / (n - 1) : (float)plotW / 2;
    Pen linePen(toGdiColor(lineColor), 2.5f);
    vector<PointF> points;

    for (int i = 0; i < n; i++) {
        float x = plotLeft + i * stepX;
        float y = plotTop + plotH - (float)series[i].second / maxVal * plotH;
        points.push_back(PointF(x, y));
    }

    // 连线
    if (n >= 2) g.DrawLines(&linePen, points.data(), n);

    // 数据点圆点 + 标签
    SolidBrush pointBrush(toGdiColor(lineColor));
    for (int i = 0; i < n; i++) {
        float x = points[i].X, y = points[i].Y;
        g.FillEllipse(&pointBrush, (INT)(x - 4), (INT)(y - 4), 8, 8);

        // 月份标签（X轴）
        wstring monLabel = wstring(series[i].first.begin(), series[i].first.end());
        g.DrawString(monLabel.c_str(), -1, &labelFont,
            PointF(x - 15, plotTop + plotH + 5), &labelBrush);

        // 数值标签
        wstring valLabel = to_wstring(series[i].second);
        g.DrawString(valLabel.c_str(), -1, &labelFont, PointF(x - 5, y - 18), &titleBrush);
    }
}

void ChartWindow::drawPieChart(Graphics& g, int left, int top, int width, int height,
    const vector<pair<string, int>>& segments, const wstring& title) {

    // 背景
    SolidBrush bgBrush(Color(255, 255, 255));
    Pen borderPen(Color(200, 200, 200));
    g.FillRectangle(&bgBrush, left, top, width, height);
    g.DrawRectangle(&borderPen, left, top, width, height);

    // 标题
    Font titleFont(L"Microsoft YaHei", 11, FontStyleBold);
    SolidBrush titleBrush(Color(60, 60, 60));
    g.DrawString(title.c_str(), -1, &titleFont, PointF(left + 10, top + 5), &titleBrush);

    if (segments.empty()) return;

    int total = 0;
    for (const auto& s : segments) total += s.second;
    if (total == 0) return;

    COLORREF colors[] = {
        RGB(70, 150, 230),   // 蓝色
        RGB(240, 140, 60),   // 橙色
        RGB(80, 190, 120),   // 绿色
        RGB(200, 90, 90),    // 红色
        RGB(160, 100, 210),  // 紫色
    };

    int cx = left + width / 3;
    int cy = top + height / 2 + 5;
    int radius = min(width / 3, height / 2) - 15;

    float startAngle = 0;
    Font labelFont(L"Microsoft YaHei", 9);
    for (size_t i = 0; i < segments.size(); i++) {
        float sweep = (float)segments[i].second / total * 360.0f;

        SolidBrush sliceBrush(toGdiColor(colors[i % 5]));
        g.FillPie(&sliceBrush, cx - radius, cy - radius, radius * 2, radius * 2,
            startAngle, sweep);
        Pen slicePen(Color(255, 255, 255), 2);
        g.DrawPie(&slicePen, cx - radius, cy - radius, radius * 2, radius * 2,
            startAngle, sweep);
        startAngle += sweep;
    }

    // 图例
    int legendX = left + width * 2 / 3 - 20;
    int legendY = top + height / 2 - (int)segments.size() * 12;
    for (size_t i = 0; i < segments.size(); i++) {
        SolidBrush legendBrush(toGdiColor(colors[i % 5]));
        g.FillRectangle(&legendBrush, legendX, legendY + i * 25, 14, 14);

        wstring label = wstring(segments[i].first.begin(), segments[i].first.end())
            + L" (" + to_wstring(segments[i].second) + L"本)";
        SolidBrush textBrush(Color(80, 80, 80));
        g.DrawString(label.c_str(), -1, &labelFont,
            PointF(legendX + 20, legendY + i * 25 - 2), &textBrush);
    }
}

void ChartWindow::drawBarChart(Graphics& g, int left, int top, int width, int height,
    const vector<pair<string, int>>& series, const wstring& title, COLORREF barColor) {

    // 背景
    SolidBrush bgBrush(Color(255, 255, 255));
    Pen borderPen(Color(200, 200, 200));
    g.FillRectangle(&bgBrush, left, top, width, height);
    g.DrawRectangle(&borderPen, left, top, width, height);

    // 标题
    Font titleFont(L"Microsoft YaHei", 11, FontStyleBold);
    SolidBrush titleBrush(Color(60, 60, 60));
    g.DrawString(title.c_str(), -1, &titleFont, PointF(left + 10, top + 5), &titleBrush);

    if (series.empty()) {
        Font noDataFont(L"Microsoft YaHei", 10);
        SolidBrush grayBrush(Color(150, 150, 150));
        g.DrawString(L"暂无数据", -1, &noDataFont,
            PointF(left + width / 2 - 25, top + height / 2), &grayBrush);
        return;
    }

    int margin = 30;
    int plotLeft = left + margin;
    int plotTop = top + 30;
    int plotW = width - margin - 10;
    int plotH = height - 60;

    // 坐标轴
    Pen axisPen(Color(180, 180, 180));
    g.DrawLine(&axisPen, plotLeft, plotTop, plotLeft, plotTop + plotH);
    g.DrawLine(&axisPen, plotLeft, plotTop + plotH, plotLeft + plotW, plotTop + plotH);

    int maxVal = 0;
    for (const auto& s : series) if (s.second > maxVal) maxVal = s.second;
    if (maxVal == 0) maxVal = 100;
    maxVal = (maxVal / 5 + 1) * 5;

    int n = (int)series.size();
    float barW = min(30.0f, (float)plotW / n - 10);
    float gap = (n > 0) ? (float)plotW / n : 0;

    SolidBrush barBrush(toGdiColor(barColor));
    Font labelFont(L"Microsoft YaHei", 8);
    SolidBrush labelBrush(Color(120, 120, 120));

    for (int i = 0; i < n; i++) {
        float barH = (float)series[i].second / maxVal * plotH;
        float x = plotLeft + i * gap + (gap - barW) / 2;
        float y = plotTop + plotH - barH;

        g.FillRectangle(&barBrush, x, y, barW, barH);
        Pen barOutlinePen(Color(255, 255, 255), 1);
        g.DrawRectangle(&barOutlinePen, x, y, barW, barH);

        // 数值标签
        wstring valLabel = to_wstring(series[i].second);
        g.DrawString(valLabel.c_str(), -1, &labelFont, PointF(x, y - 16), &titleBrush);

        // X轴标签
        wstring monLabel = wstring(series[i].first.begin(), series[i].first.end());
        g.DrawString(monLabel.c_str(), -1, &labelFont,
            PointF(x - 5, plotTop + plotH + 5), &labelBrush);
    }
}
