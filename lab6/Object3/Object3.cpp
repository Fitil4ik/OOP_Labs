// Object3.cpp : Defines the entry point for the application.
//

#define NOMINMAX
#include "framework.h"
#include "Object3.h"
#include <vector>
#include <string>
#include <algorithm>
#include <cstdio>
#include <cwchar>

#define MAX_LOADSTRING 100

#define ID_MSG_OBJ3_READY  10003
#define ID_MSG_OBJ3_RUN    10004
#define ID_MSG_OBJ3_DONE   10005

// Global Variables:
HINSTANCE hInst;                                // current instance
WCHAR szTitle[MAX_LOADSTRING];                  // The title bar text
WCHAR szWindowClass[MAX_LOADSTRING];            // the main window class name

HWND g_hWndLab6 = NULL;
std::vector<POINT> g_plotPoints;

// Forward declarations of functions included in this code module:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

std::wstring GetUnicodeTextFromClipboard(HWND hWnd);
void LoadAndSortPointsFromClipboard(HWND hWnd);
void DrawGraph(HDC hdc, const RECT& rcClient);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR    lpCmdLine,
    _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);

    if (lpCmdLine && lpCmdLine[0] != L'\0')
    {
        unsigned long long rawHwnd = _wcstoui64(lpCmdLine, nullptr, 10);
        if (rawHwnd != 0)
            g_hWndLab6 = (HWND)(UINT_PTR)rawHwnd;
    }

    // Initialize global strings
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    wcscpy_s(szWindowClass, L"OBJECT3_CLASS");
    MyRegisterClass(hInstance);

    // Perform application initialization:
    if (!InitInstance(hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_OBJECT3));

    MSG msg;

    // Main message loop:
    while (GetMessage(&msg, nullptr, 0, 0))
    {
        if (!TranslateAccelerator(msg.hwnd, hAccelTable, &msg))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

    return (int)msg.wParam;
}



//
//  FUNCTION: MyRegisterClass()
//
//  PURPOSE: Registers the window class.
//
ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex;

    wcex.cbSize = sizeof(WNDCLASSEX);

    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc;
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_OBJECT3));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_OBJECT3);
    wcex.lpszClassName = szWindowClass;
    wcex.hIconSm = LoadIcon(wcex.hInstance, MAKEINTRESOURCE(IDI_SMALL));

    return RegisterClassExW(&wcex);
}

//
//   FUNCTION: InitInstance(HINSTANCE, int)
//
//   PURPOSE: Saves instance handle and creates main window
//
//   COMMENTS:
//
//        In this function, we save the instance handle in a global variable and
//        create and display the main program window.
//
BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
    hInst = hInstance; // Store instance handle in our global variable

    RECT rcWork{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &rcWork, 0);
    int totalW = rcWork.right - rcWork.left;
    int totalH = rcWork.bottom - rcWork.top;

    HWND hWnd = CreateWindowW(szWindowClass, L"Object3 - Графік y = f(x)", WS_OVERLAPPEDWINDOW,
        rcWork.left + totalW * 58 / 100, rcWork.top, totalW - totalW * 58 / 100, totalH,
        nullptr, nullptr, hInstance, nullptr);

    if (!hWnd)
    {
        return FALSE;
    }

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    return TRUE;
}

std::wstring GetUnicodeTextFromClipboard(HWND hWnd)
{
    std::wstring result;
    if (!IsClipboardFormatAvailable(CF_UNICODETEXT))
        return result;

    if (!OpenClipboard(hWnd))
        return result;

    HGLOBAL hglb = GetClipboardData(CF_UNICODETEXT);
    if (hglb != NULL)
    {
        const wchar_t* lptstr = (const wchar_t*)GlobalLock(hglb);
        if (lptstr != NULL)
        {
            result = lptstr;
            GlobalUnlock(hglb);
        }
    }

    CloseClipboard();
    return result;
}

void LoadAndSortPointsFromClipboard(HWND hWnd)
{
    std::wstring text = GetUnicodeTextFromClipboard(hWnd);
    g_plotPoints.clear();

    if (!text.empty())
    {
        size_t pos = 0;
        bool isFirstLine = true;

        while (pos < text.size())
        {
            size_t endLine = text.find(L'\n', pos);
            if (endLine == std::wstring::npos)
                endLine = text.size();

            std::wstring line = text.substr(pos, endLine - pos);
            if (!line.empty() && line.back() == L'\r')
                line.pop_back();

            pos = endLine + 1;

            if (line.empty())
                continue;

            if (isFirstLine)
            {
                isFirstLine = false;
                if (line.find(L'x') != std::wstring::npos || line.find(L'X') != std::wstring::npos)
                    continue;
            }

            int x = 0, y = 0;
            if (swscanf_s(line.c_str(), L"%d %d", &x, &y) == 2)
            {
                g_plotPoints.push_back(POINT{ x, y });
            }
        }

        std::sort(g_plotPoints.begin(), g_plotPoints.end(), [](const POINT& a, const POINT& b) {
            if (a.x != b.x) return a.x < b.x;
            return a.y < b.y;
            });
    }

    InvalidateRect(hWnd, NULL, TRUE);

    if (g_hWndLab6 != NULL)
    {
        PostMessageW(g_hWndLab6, WM_COMMAND, MAKEWPARAM(ID_MSG_OBJ3_DONE, 0), (LPARAM)hWnd);
    }
}

void DrawGraph(HDC hdc, const RECT& rcClient)
{
    if (g_plotPoints.empty())
    {
        TextOutW(hdc, 15, 15, L"Очікування даних у буфері обміну...", 35);
        return;
    }

    const int marginLeft = 65;
    const int marginRight = 35;
    const int marginTop = 40;
    const int marginBottom = 45;

    int plotLeft = marginLeft;
    int plotRight = rcClient.right - marginRight;
    int plotTop = marginTop;
    int plotBottom = rcClient.bottom - marginBottom;

    if (plotRight - plotLeft < 60 || plotBottom - plotTop < 60)
        return;

    int minX = g_plotPoints.front().x;
    int maxX = g_plotPoints.back().x;
    int minY = g_plotPoints[0].y;
    int maxY = g_plotPoints[0].y;

    for (const auto& pt : g_plotPoints)
    {
        if (pt.y < minY) minY = pt.y;
        if (pt.y > maxY) maxY = pt.y;
    }

    if (minX == maxX) { minX -= 1; maxX += 1; }
    if (minY == maxY) { minY -= 1; maxY += 1; }

    auto toScreenX = [&](double x) -> int {
        return plotLeft + (int)((x - minX) * (plotRight - plotLeft) / (double)(maxX - minX) + 0.5);
        };
    auto toScreenY = [&](double y) -> int {
        return plotBottom - (int)((y - minY) * (plotBottom - plotTop) / (double)(maxY - minY) + 0.5);
        };

    wchar_t titleBuf[128]{};
    swprintf_s(titleBuf, L"Графік y = f(x) (%zu точок, x: [%d..%d], y: [%d..%d])",
        g_plotPoints.size(), minX, maxX, minY, maxY);
    TextOutW(hdc, plotLeft, 10, titleBuf, (int)wcslen(titleBuf));

    HPEN hGridPen = CreatePen(PS_DOT, 1, RGB(215, 215, 215));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hGridPen);
    SetBkMode(hdc, TRANSPARENT);

    int axisY_screen = (minY <= 0 && maxY >= 0) ? toScreenY(0) : plotBottom;
    int axisX_screen = (minX <= 0 && maxX >= 0) ? toScreenX(0) : plotLeft;

    const int ticks = 6;
    wchar_t labelBuf[32]{};

    for (int i = 0; i <= ticks; ++i)
    {
        double valX = minX + (maxX - minX) * i / (double)ticks;
        int sx = toScreenX(valX);

        MoveToEx(hdc, sx, plotTop, NULL);
        LineTo(hdc, sx, plotBottom);

        swprintf_s(labelBuf, L"%d", (int)(valX >= 0 ? valX + 0.5 : valX - 0.5));
        int labelY = (axisY_screen + 18 <= rcClient.bottom - 16) ? (axisY_screen + 5) : (plotBottom + 5);
        TextOutW(hdc, sx - 12, labelY, labelBuf, (int)wcslen(labelBuf));
    }

    for (int i = 0; i <= ticks; ++i)
    {
        double valY = minY + (maxY - minY) * i / (double)ticks;
        int sy = toScreenY(valY);

        MoveToEx(hdc, plotLeft, sy, NULL);
        LineTo(hdc, plotRight, sy);

        swprintf_s(labelBuf, L"%d", (int)(valY >= 0 ? valY + 0.5 : valY - 0.5));
        int labelX = (axisX_screen - 48 >= 5) ? (axisX_screen - 42) : 8;
        TextOutW(hdc, labelX, sy - 8, labelBuf, (int)wcslen(labelBuf));
    }

    SelectObject(hdc, hOldPen);
    DeleteObject(hGridPen);

    HPEN hAxisPen = CreatePen(PS_SOLID, 2, RGB(40, 40, 40));
    hOldPen = (HPEN)SelectObject(hdc, hAxisPen);

    MoveToEx(hdc, plotLeft, axisY_screen, NULL);
    LineTo(hdc, plotRight + 10, axisY_screen);
    LineTo(hdc, plotRight + 3, axisY_screen - 4);
    MoveToEx(hdc, plotRight + 10, axisY_screen, NULL);
    LineTo(hdc, plotRight + 3, axisY_screen + 4);
    TextOutW(hdc, plotRight + 14, axisY_screen - 8, L"X", 1);

    MoveToEx(hdc, axisX_screen, plotBottom, NULL);
    LineTo(hdc, axisX_screen, plotTop - 10);
    LineTo(hdc, axisX_screen - 4, plotTop - 3);
    MoveToEx(hdc, axisX_screen, plotTop - 10, NULL);
    LineTo(hdc, axisX_screen + 4, plotTop - 3);
    TextOutW(hdc, axisX_screen - 16, plotTop - 18, L"Y", 1);

    SelectObject(hdc, hOldPen);
    DeleteObject(hAxisPen);

    HPEN hGraphPen = CreatePen(PS_SOLID, 2, RGB(0, 102, 204));
    hOldPen = (HPEN)SelectObject(hdc, hGraphPen);

    int firstSx = toScreenX(g_plotPoints[0].x);
    int firstSy = toScreenY(g_plotPoints[0].y);
    MoveToEx(hdc, firstSx, firstSy, NULL);

    for (size_t i = 1; i < g_plotPoints.size(); ++i)
    {
        LineTo(hdc, toScreenX(g_plotPoints[i].x), toScreenY(g_plotPoints[i].y));
    }

    SelectObject(hdc, hOldPen);
    DeleteObject(hGraphPen);

    HBRUSH hPtBrush = CreateSolidBrush(RGB(220, 40, 40));
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, hPtBrush);
    for (const auto& pt : g_plotPoints)
    {
        int sx = toScreenX(pt.x);
        int sy = toScreenY(pt.y);
        Ellipse(hdc, sx - 3, sy - 3, sx + 3, sy + 3);
    }
    SelectObject(hdc, hOldBrush);
    DeleteObject(hPtBrush);
}

//
//  FUNCTION: WndProc(HWND, UINT, WPARAM, LPARAM)
//
//  PURPOSE: Processes messages for the main window.
//
//  WM_COMMAND  - process the application menu
//  WM_PAINT    - Paint the main window
//  WM_DESTROY  - post a quit message and return
//
//
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_CREATE:
        if (g_hWndLab6 != NULL)
        {
            PostMessageW(g_hWndLab6, WM_COMMAND, MAKEWPARAM(ID_MSG_OBJ3_READY, 0), (LPARAM)hWnd);
        }
        break;

    case WM_COMMAND:
    {
        int wmId = LOWORD(wParam);
        // Parse the menu selections:
        switch (wmId)
        {
        case ID_MSG_OBJ3_RUN:
            if (lParam != 0)
                g_hWndLab6 = (HWND)lParam;
            LoadAndSortPointsFromClipboard(hWnd);
            break;

        case IDM_ABOUT:
            DialogBoxW(hInst, MAKEINTRESOURCEW(IDD_ABOUTBOX), hWnd, About);
            break;

        case IDM_EXIT:
            DestroyWindow(hWnd);
            break;

        default:
            return DefWindowProcW(hWnd, message, wParam, lParam);
        }
    }
    break;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        RECT rcClient{};
        GetClientRect(hWnd, &rcClient);
        DrawGraph(hdc, rcClient);

        EndPaint(hWnd, &ps);
    }
    break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProcW(hWnd, message, wParam, lParam);
    }
    return 0;
}

// Message handler for about box.
INT_PTR CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, LOWORD(wParam));
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
}