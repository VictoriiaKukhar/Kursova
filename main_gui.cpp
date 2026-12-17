#include <windows.h>
#include <vector>
#include <string>
#include <algorithm>
#include "system_info.h"

using namespace std;

// Дані моніторингу
SystemMetrics currentMetrics;

// Історія показників для графіків
vector<double> cpuHistory;
vector<double> ramHistory;

// Малювання тексту
void drawText(HDC hdc, int x, int y,
              const string& text, int size,
              COLORREF color)
{
    HFONT font = CreateFontA(
        size, 0, 0, 0, FW_NORMAL,
        FALSE, FALSE, FALSE,
        DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY,
        DEFAULT_PITCH,
        "Segoe UI"
    );

    HFONT oldFont = (HFONT)SelectObject(hdc, font);

    SetTextColor(hdc, color);
    SetBkMode(hdc, TRANSPARENT);

    TextOutA(hdc, x, y, text.c_str(), (int)text.length());

    SelectObject(hdc, oldFont);
    DeleteObject(font);
}

// Малювання картки
void drawCard(HDC hdc, int x, int y,
              int width, int height)
{
    HBRUSH brush = CreateSolidBrush(RGB(35, 43, 58));
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(55, 65, 85));

    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);
    HPEN oldPen = (HPEN)SelectObject(hdc, pen);

    RoundRect(hdc, x, y, x + width, y + height, 15, 15);

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);

    DeleteObject(brush);
    DeleteObject(pen);
}

// Малювання смуги навантаження
void drawProgressBar(HDC hdc, int x, int y,
                     int width, double percent,
                     COLORREF color)
{
    HBRUSH background = CreateSolidBrush(RGB(55, 65, 85));
    RECT bg = {x, y, x + width, y + 9};

    FillRect(hdc, &bg, background);
    DeleteObject(background);

    int fillWidth = (int)(width *
        max(0.0, min(100.0, percent)) / 100.0);

    HBRUSH foreground = CreateSolidBrush(color);

    RECT fg = {x, y, x + fillWidth, y + 9};

    FillRect(hdc, &fg, foreground);
    DeleteObject(foreground);
}

// Малювання графіка
void drawGraph(HDC hdc, int x, int y,
               int width, int height,
               const vector<double>& history,
               COLORREF color)
{
    // Фон графіка
    HBRUSH brush = CreateSolidBrush(RGB(27, 35, 48));
    RECT area = {x, y, x + width, y + height};

    FillRect(hdc, &area, brush);
    DeleteObject(brush);

    // Горизонтальні лінії
    HPEN gridPen = CreatePen(
        PS_SOLID, 1, RGB(55, 65, 85));

    HPEN oldPen = (HPEN)SelectObject(hdc, gridPen);

    for (int i = 1; i < 4; i++)
    {
        int lineY = y + i * height / 4;

        MoveToEx(hdc, x, lineY, NULL);
        LineTo(hdc, x + width, lineY);
    }

    // Лінія показників
    HPEN graphPen = CreatePen(PS_SOLID, 2, color);
    SelectObject(hdc, graphPen);

    if (history.size() > 1)
    {
        for (size_t i = 0; i < history.size(); i++)
        {
            int pointX = x +
                (int)(i * width / (history.size() - 1));

            int pointY = y + height -
                (int)(history[i] * height / 100.0);

            if (i == 0)
                MoveToEx(hdc, pointX, pointY, NULL);
            else
                LineTo(hdc, pointX, pointY);
        }
    }

    SelectObject(hdc, oldPen);

    DeleteObject(gridPen);
    DeleteObject(graphPen);
}

// Малювання всього інтерфейсу
void drawInterface(HWND hwnd, HDC hdc)
{
    RECT rect;
    GetClientRect(hwnd, &rect);

    // Темний фон
    HBRUSH background = CreateSolidBrush(RGB(20, 27, 39));
    FillRect(hdc, &rect, background);
    DeleteObject(background);

    // Заголовок
    drawText(hdc, 30, 20, "PC MONITOR", 28,
             RGB(255, 255, 255));

    drawText(hdc, 32, 60,
             "Computer system monitoring",
             14, RGB(155, 170, 190));

    drawText(hdc, 790, 35,
             "LIVE MONITORING", 13,
             RGB(52, 211, 153));

    // Картка процесора
    drawCard(hdc, 30, 105, 290, 145);

    drawText(hdc, 50, 125, "CPU USAGE", 14,
             RGB(150, 180, 220));

    drawText(hdc, 50, 160,
             to_string((int)currentMetrics.cpuUsage) + "%",
             34, RGB(96, 165, 250));

    drawProgressBar(hdc, 50, 215, 245,
                    currentMetrics.cpuUsage, RGB(96, 165, 250));

    // Картка оперативної пам'яті
    drawCard(hdc, 340, 105, 290, 145);

    drawText(hdc, 360, 125, "RAM USAGE", 14,
             RGB(190, 170, 230));

    drawText(hdc, 360, 160,
             to_string((int)currentMetrics.ramUsage) + "%",
             34, RGB(167, 139, 250));

    drawText(hdc, 360, 205,
             to_string((int)(currentMetrics.usedRAM * 100) / 100.0)
             + " GB / " +
             to_string((int)(currentMetrics.totalRAM * 100) / 100.0)
             + " GB",
             13, RGB(190, 200, 215));

    drawProgressBar(hdc, 360, 225, 245,
                    currentMetrics.ramUsage, RGB(167, 139, 250));

    // Картка диска
    drawCard(hdc, 650, 105, 290, 145);

    drawText(hdc, 670, 125, "DISK D:", 14,
             RGB(120, 210, 170));

    if (currentMetrics.freeDisk >= 0)
    {
        drawText(hdc, 670, 160,
                 to_string((int)currentMetrics.freeDisk) + " GB",
                 32, RGB(52, 211, 153));

        drawText(hdc, 670, 205,
                 "Free space", 13,
                 RGB(190, 200, 215));

        drawText(hdc, 670, 225,
                 "Total: " + to_string((int)currentMetrics.totalDisk)
                 + " GB",
                 12, RGB(190, 200, 215));
    }
    else
    {
        drawText(hdc, 670, 165,
                 "Drive D: unavailable", 17,
                 RGB(248, 113, 113));
    }

    // Графік процесора
    drawCard(hdc, 30, 275, 445, 300);

    drawText(hdc, 50, 295,
             "CPU PERFORMANCE", 15,
             RGB(255, 255, 255));

    drawGraph(hdc, 55, 345, 395, 195,
              cpuHistory, RGB(96, 165, 250));

    // Графік оперативної пам'яті
    drawCard(hdc, 495, 275, 445, 300);

    drawText(hdc, 515, 295,
             "RAM PERFORMANCE", 15,
             RGB(255, 255, 255));

    drawGraph(hdc, 520, 345, 395, 195,
              ramHistory, RGB(167, 139, 250));

    // Нижня частина вікна
    drawText(hdc, 32, 610,
             "Data updates every second",
             13, RGB(155, 170, 190));

    drawText(hdc, 32, 640,
             "PC Monitor | System resources dashboard",
             12, RGB(110, 125, 145));
}

// Оновлення даних
void updateData(HWND hwnd)
{
    updateSystemMetrics(currentMetrics);

    // Зберігаємо останні 60 вимірювань
    cpuHistory.push_back(currentMetrics.cpuUsage);
    ramHistory.push_back(currentMetrics.ramUsage);

    if (cpuHistory.size() > 60)
        cpuHistory.erase(cpuHistory.begin());

    if (ramHistory.size() > 60)
        ramHistory.erase(ramHistory.begin());

    saveDataToCSV(currentMetrics);

    // Перемальовуємо вікно
    InvalidateRect(hwnd, NULL, FALSE);
}

// Обробка повідомлень Windows
LRESULT CALLBACK WindowProcedure(
    HWND hwnd, UINT message,
    WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
        case WM_CREATE:
        {
            updateData(hwnd);
            SetTimer(hwnd, 1, 1000, NULL);
            return 0;
        }

        case WM_TIMER:
        {
            updateData(hwnd);
            return 0;
        }

        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            // Малюємо інтерфейс
            drawInterface(hwnd, hdc);

            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DESTROY:
        {
            KillTimer(hwnd, 1);
            PostQuitMessage(0);
            return 0;
        }
    }

    return DefWindowProc(hwnd, message, wParam, lParam);
}

// Головна функція
int WINAPI WinMain(
    HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    LPSTR lpCmdLine,
    int nCmdShow)
{
    // Реєстрація класу вікна
    const char CLASS_NAME[] = "PCMonitorWindow";

    WNDCLASSA wc = {};

    wc.lpfnWndProc = WindowProcedure;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(
        RGB(20, 27, 39));

    RegisterClassA(&wc);

    // Створення вікна
    HWND hwnd = CreateWindowExA(
        0,
        CLASS_NAME,
        "PC Monitor",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        1000, 720,
        NULL, NULL,
        hInstance, NULL
    );

    if (hwnd == NULL)
        return 0;

    ShowWindow(hwnd, nCmdShow);

    // Цикл обробки повідомлень
    MSG msg = {};

    while (GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}
