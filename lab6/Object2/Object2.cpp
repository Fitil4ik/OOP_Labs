// Object2.cpp : Defines the entry point for the application.
//

#define NOMINMAX
#include "framework.h"
#include "Object2.h"
#include <vector>
#include <string>
#include <random>
#include <algorithm>
#include <cstdio>
#include <cwchar>

#define MAX_LOADSTRING 100

#define ID_MSG_OBJ2_READY  10001
#define ID_MSG_OBJ2_DONE   10002

// Global Variables:
HINSTANCE hInst;                                // current instance
WCHAR szTitle[MAX_LOADSTRING];                  // The title bar text
WCHAR szWindowClass[MAX_LOADSTRING];            // the main window class name

HWND g_hWndLab6 = NULL;
std::vector<POINT> g_points;
long g_lastParams[5] = { 0 };
int g_scrollPos = 0;

std::mt19937 g_rng(std::random_device{}());

// Forward declarations of functions included in this code module:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

int  PutUnicodeTextToClipboard(HWND hWnd, const std::wstring& text);
void ProcessIncomingParams(HWND hWnd, HWND hWndSender, const long params[5]);
void UpdateScrollBar(HWND hWnd);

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
    wcscpy_s(szWindowClass, L"OBJECT2_CLASS");
    MyRegisterClass(hInstance);

    // Perform application initialization:
    if (!InitInstance(hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_OBJECT2));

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
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_OBJECT2));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_OBJECT2);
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

    HWND hWnd = CreateWindowW(szWindowClass, L"Object2 - Генератор пар (x, y)",
        WS_OVERLAPPEDWINDOW | WS_VSCROLL,
        rcWork.left + totalW * 26 / 100, rcWork.top, totalW * 32 / 100, totalH,
        nullptr, nullptr, hInstance, nullptr);

    if (!hWnd)
    {
        return FALSE;
    }

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    return TRUE;
}

void UpdateScrollBar(HWND hWnd)
{
    RECT rcClient{};
    GetClientRect(hWnd, &rcClient);

    const int startY = 38;
    const int rowH = 20;
    const int colW = 140;

    int numCols = (std::max)(1, (int)(rcClient.right - 20) / colW);
    int totalRows = (int)((g_points.size() + numCols - 1) / numCols);
    int visibleRows = (std::max)(1, (int)(rcClient.bottom - startY - 8) / rowH);

    SCROLLINFO si{};
    si.cbSize = sizeof(si);
    si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
    si.nMin = 0;
    si.nMax = (totalRows > 0) ? (totalRows - 1) : 0;
    si.nPage = (UINT)visibleRows;

    int maxScroll = (std::max)(0, si.nMax - (int)si.nPage + 1);
    if (g_scrollPos > maxScroll)
        g_scrollPos = maxScroll;
    if (g_scrollPos < 0)
        g_scrollPos = 0;

    si.nPos = g_scrollPos;
    SetScrollInfo(hWnd, SB_VERT, &si, TRUE);
}

int PutUnicodeTextToClipboard(HWND hWnd, const std::wstring& text)
{
    if (text.empty())
        return 0;

    size_t bytesCount = (text.size() + 1) * sizeof(wchar_t);
    HGLOBAL hglbCopy = GlobalAlloc(GMEM_MOVEABLE, bytesCount);
    if (hglbCopy == NULL)
        return 0;

    wchar_t* pTmp = (wchar_t*)GlobalLock(hglbCopy);
    if (pTmp == NULL)
    {
        GlobalFree(hglbCopy);
        return 0;
    }

    memcpy(pTmp, text.c_str(), bytesCount);
    GlobalUnlock(hglbCopy);

    if (!OpenClipboard(hWnd))
    {
        GlobalFree(hglbCopy);
        return 0;
    }

    EmptyClipboard();
    SetClipboardData(CF_UNICODETEXT, hglbCopy);
    CloseClipboard();
    return 1;
}

void ProcessIncomingParams(HWND hWnd, HWND hWndSender, const long params[5])
{
    if (hWndSender != NULL)
        g_hWndLab6 = hWndSender;

    for (int i = 0; i < 5; ++i)
        g_lastParams[i] = params[i];

    int nPoint = (int)params[0];
    int xMin = (int)params[1];
    int xMax = (int)params[2];
    int yMin = (int)params[3];
    int yMax = (int)params[4];

    if (xMin > xMax) std::swap(xMin, xMax);
    if (yMin > yMax) std::swap(yMin, yMax);

    std::uniform_int_distribution<int> distX(xMin, xMax);
    std::uniform_int_distribution<int> distY(yMin, yMax);

    g_points.clear();
    g_points.reserve(nPoint);

    std::wstring clipText = L"x\ty\r\n";
    wchar_t lineBuf[64]{};

    for (int i = 0; i < nPoint; ++i)
    {
        int x = distX(g_rng);
        int y = distY(g_rng);
        g_points.push_back(POINT{ x, y });

        swprintf_s(lineBuf, L"%d\t%d\r\n", x, y);
        clipText += lineBuf;
    }

    PutUnicodeTextToClipboard(hWnd, clipText);

    g_scrollPos = 0;
    UpdateScrollBar(hWnd);
    InvalidateRect(hWnd, NULL, TRUE);

    if (g_hWndLab6 != NULL)
    {
        PostMessageW(g_hWndLab6, WM_COMMAND, MAKEWPARAM(ID_MSG_OBJ2_DONE, 0), (LPARAM)hWnd);
    }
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
        UpdateScrollBar(hWnd);
        if (g_hWndLab6 != NULL)
        {
            PostMessageW(g_hWndLab6, WM_COMMAND, MAKEWPARAM(ID_MSG_OBJ2_READY, 0), (LPARAM)hWnd);
        }
        break;

    case WM_SIZE:
        UpdateScrollBar(hWnd);
        break;

    case WM_VSCROLL:
    {
        SCROLLINFO si{};
        si.cbSize = sizeof(si);
        si.fMask = SIF_ALL;
        GetScrollInfo(hWnd, SB_VERT, &si);

        int oldPos = si.nPos;
        switch (LOWORD(wParam))
        {
        case SB_LINEUP:     si.nPos -= 1; break;
        case SB_LINEDOWN:   si.nPos += 1; break;
        case SB_PAGEUP:     si.nPos -= (int)si.nPage; break;
        case SB_PAGEDOWN:   si.nPos += (int)si.nPage; break;
        case SB_THUMBTRACK: si.nPos = si.nTrackPos; break;
        case SB_TOP:        si.nPos = si.nMin; break;
        case SB_BOTTOM:     si.nPos = si.nMax; break;
        }

        si.fMask = SIF_POS;
        SetScrollInfo(hWnd, SB_VERT, &si, TRUE);
        GetScrollInfo(hWnd, SB_VERT, &si);

        if (si.nPos != oldPos)
        {
            g_scrollPos = si.nPos;
            InvalidateRect(hWnd, NULL, TRUE);
        }
    }
    break;

    case WM_MOUSEWHEEL:
    {
        int delta = GET_WHEEL_DELTA_WPARAM(wParam);
        int step = (delta / WHEEL_DELTA) * 3;
        if (step != 0)
        {
            SCROLLINFO si{};
            si.cbSize = sizeof(si);
            si.fMask = SIF_ALL;
            GetScrollInfo(hWnd, SB_VERT, &si);

            int oldPos = si.nPos;
            si.nPos -= step;
            si.fMask = SIF_POS;
            SetScrollInfo(hWnd, SB_VERT, &si, TRUE);
            GetScrollInfo(hWnd, SB_VERT, &si);

            if (si.nPos != oldPos)
            {
                g_scrollPos = si.nPos;
                InvalidateRect(hWnd, NULL, TRUE);
            }
        }
    }
    break;

    case WM_COPYDATA:
    {
        COPYDATASTRUCT* pCds = (COPYDATASTRUCT*)lParam;
        if (pCds && pCds->cbData >= 5 * sizeof(long) && pCds->lpData != nullptr)
        {
            const long* pData = (const long*)pCds->lpData;
            ProcessIncomingParams(hWnd, (HWND)wParam, pData);
        }
        return TRUE;
    }

    case WM_COMMAND:
    {
        int wmId = LOWORD(wParam);
        // Parse the menu selections:
        switch (wmId)
        {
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

        if (g_points.empty())
        {
            TextOutW(hdc, 15, 15, L"Очікування параметрів від Lab6...", 33);
        }
        else
        {
            wchar_t header[160]{};
            swprintf_s(header, L"Згенеровано %zu пар (x: [%ld..%ld], y: [%ld..%ld]):",
                g_points.size(), g_lastParams[1], g_lastParams[2], g_lastParams[3], g_lastParams[4]);
            TextOutW(hdc, 12, 10, header, (int)wcslen(header));

            const int startY = 38;
            const int rowH = 20;
            const int colW = 140;

            int numCols = (std::max)(1, (int)(rcClient.right - 20) / colW);
            int totalRows = (int)((g_points.size() + numCols - 1) / numCols);
            int visibleRows = (std::max)(1, (int)(rcClient.bottom - startY - 8) / rowH);

            int endRow = (std::min)(totalRows, g_scrollPos + visibleRows + 1);

            for (int row = g_scrollPos; row < endRow; ++row)
            {
                int yPos = startY + (row - g_scrollPos) * rowH;
                for (int col = 0; col < numCols; ++col)
                {
                    size_t idx = (size_t)row * numCols + col;
                    if (idx >= g_points.size())
                        break;

                    int xPos = 12 + col * colW;
                    wchar_t rowStr[64]{};
                    swprintf_s(rowStr, L"%zu) (%d; %d)", idx + 1, g_points[idx].x, g_points[idx].y);
                    TextOutW(hdc, xPos, yPos, rowStr, (int)wcslen(rowStr));
                }
            }
        }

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