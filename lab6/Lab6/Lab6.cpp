// Lab6.cpp : Defines the entry point for the application.
//

#define NOMINMAX
#include "framework.h"
#include "Lab6.h"
#include <cstdio>
#include <cwchar>
#include <string>

#define MAX_LOADSTRING 100

#define ID_MSG_OBJ2_READY  10001
#define ID_MSG_OBJ2_DONE   10002
#define ID_MSG_OBJ3_READY  10003
#define ID_MSG_OBJ3_RUN    10004
#define ID_MSG_OBJ3_DONE   10005

enum SystemState {
    STATE_IDLE = 0,
    STATE_WAIT_OBJ2_START = 2,
    STATE_WAIT_OBJ2_DONE = 3,
    STATE_WAIT_OBJ3_START = 6,
    STATE_WAIT_OBJ3_DONE = 8
};

// Global Variables:
HINSTANCE hInst;                                // current instance
WCHAR szTitle[MAX_LOADSTRING];                  // The title bar text
WCHAR szWindowClass[MAX_LOADSTRING];            // the main window class name

HWND g_hMainWnd = NULL;
HWND g_hWndObj2 = NULL;
HWND g_hWndObj3 = NULL;

SystemState g_state = STATE_IDLE;
long g_params[5] = { 15, -50, 100, -40, 80 };
std::wstring g_statusText = L"Стан 0: Очікування запуску.\r\nОберіть меню: Робота -> Запустити обробку...";

// Forward declarations of functions included in this code module:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    ParamsDlgProc(HWND, UINT, WPARAM, LPARAM);

void StartWorkflow(HWND hWnd);
void ArrangeChildWindows(HWND hMainWnd);
bool LaunchSiblingProcess(const wchar_t* exeName, HWND hParentWnd);
int  SendCopyData(HWND hWndDest, HWND hWndSrc, void* lp, DWORD cb);
void UpdateStatus(HWND hWnd, const std::wstring& text);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR    lpCmdLine,
    _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    // Initialize global strings
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    wcscpy_s(szWindowClass, L"LAB6_MANAGER_CLASS");
    MyRegisterClass(hInstance);

    // Perform application initialization:
    if (!InitInstance(hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_LAB6));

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
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_LAB6));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_LAB6);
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

    HWND hWnd = CreateWindowW(szWindowClass, L"Lab6 - Менеджер (Object1)", WS_OVERLAPPEDWINDOW,
        rcWork.left, rcWork.top, totalW * 26 / 100, totalH,
        nullptr, nullptr, hInstance, nullptr);

    if (!hWnd)
    {
        return FALSE;
    }

    g_hMainWnd = hWnd;
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    return TRUE;
}

void ArrangeChildWindows(HWND hMainWnd)
{
    RECT rcWork{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &rcWork, 0);
    int totalW = rcWork.right - rcWork.left;
    int totalH = rcWork.bottom - rcWork.top;

    int w1 = totalW * 26 / 100;
    int w2 = totalW * 32 / 100;
    int w3 = totalW - w1 - w2;

    if (hMainWnd && IsWindow(hMainWnd))
    {
        if (IsIconic(hMainWnd)) ShowWindow(hMainWnd, SW_RESTORE);
        MoveWindow(hMainWnd, rcWork.left, rcWork.top, w1, totalH, TRUE);
    }

    if (g_hWndObj2 && IsWindow(g_hWndObj2))
    {
        if (IsIconic(g_hWndObj2)) ShowWindow(g_hWndObj2, SW_RESTORE);
        MoveWindow(g_hWndObj2, rcWork.left + w1, rcWork.top, w2, totalH, TRUE);
    }

    if (g_hWndObj3 && IsWindow(g_hWndObj3))
    {
        if (IsIconic(g_hWndObj3)) ShowWindow(g_hWndObj3, SW_RESTORE);
        MoveWindow(g_hWndObj3, rcWork.left + w1 + w2, rcWork.top, w3, totalH, TRUE);
    }
}

void UpdateStatus(HWND hWnd, const std::wstring& text)
{
    g_statusText = text;
    InvalidateRect(hWnd, NULL, TRUE);
}

int SendCopyData(HWND hWndDest, HWND hWndSrc, void* lp, DWORD cb)
{
    COPYDATASTRUCT cds{};
    cds.dwData = 1;
    cds.cbData = cb;
    cds.lpData = lp;
    return (int)SendMessageW(hWndDest, WM_COPYDATA, (WPARAM)hWndSrc, (LPARAM)&cds);
}

bool LaunchSiblingProcess(const wchar_t* exeName, HWND hParentWnd)
{
    wchar_t modulePath[MAX_PATH]{};
    GetModuleFileNameW(NULL, modulePath, MAX_PATH);
    wchar_t* lastSlash = wcsrchr(modulePath, L'\\');
    if (lastSlash)
        *(lastSlash + 1) = L'\0';

    wchar_t cmdLine[MAX_PATH * 2]{};
    swprintf_s(cmdLine, L"\"%s%s\" %llu", modulePath, exeName, (unsigned long long)(UINT_PTR)hParentWnd);

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};

    BOOL ok = CreateProcessW(
        nullptr,
        cmdLine,
        nullptr,
        nullptr,
        FALSE,
        0,
        nullptr,
        modulePath,
        &si,
        &pi
    );

    if (ok)
    {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
        return true;
    }
    return false;
}

void StartWorkflow(HWND hWnd)
{
    g_hWndObj2 = FindWindowW(L"OBJECT2_CLASS", NULL);

    if (g_hWndObj2 != NULL)
    {
        ArrangeChildWindows(hWnd);
        g_state = STATE_WAIT_OBJ2_DONE;
        UpdateStatus(hWnd, L"Стан 3: Object2 знайдено.\r\nНадсилання параметрів через WM_COPYDATA...");
        SendCopyData(g_hWndObj2, hWnd, g_params, sizeof(g_params));
    }
    else
    {
        g_state = STATE_WAIT_OBJ2_START;
        UpdateStatus(hWnd, L"Стан 2: Запуск Object2.exe...");
        if (!LaunchSiblingProcess(L"Object2.exe", hWnd))
        {
            g_state = STATE_IDLE;
            MessageBoxW(hWnd, L"Не вдалося запустити Object2.exe!\nПеревірте, чи скомпільований проєкт Object2.",
                L"Помилка", MB_ICONERROR | MB_OK);
        }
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
    case WM_COMMAND:
    {
        int wmId = LOWORD(wParam);
        // Parse the menu selections:
        switch (wmId)
        {
        case IDM_RUN_WORK:
            if (DialogBoxW(hInst, MAKEINTRESOURCEW(IDD_PARAMS_DIALOG), hWnd, ParamsDlgProc) == IDOK)
            {
                StartWorkflow(hWnd);
            }
            break;

        case ID_MSG_OBJ2_READY:
            g_hWndObj2 = (HWND)lParam;
            if (g_state == STATE_WAIT_OBJ2_START && g_hWndObj2 != NULL)
            {
                ArrangeChildWindows(hWnd);
                g_state = STATE_WAIT_OBJ2_DONE;
                UpdateStatus(hWnd, L"Стан 3: Отримано HWND Object2.\r\nНадсилання параметрів...");
                SendCopyData(g_hWndObj2, hWnd, g_params, sizeof(g_params));
            }
            break;

        case ID_MSG_OBJ2_DONE:
            if (g_state == STATE_WAIT_OBJ2_DONE)
            {
                g_hWndObj3 = FindWindowW(L"OBJECT3_CLASS", NULL);
                if (g_hWndObj3 != NULL)
                {
                    ArrangeChildWindows(hWnd);
                    g_state = STATE_WAIT_OBJ3_DONE;
                    UpdateStatus(hWnd, L"Стан 8: Object2 завершив роботу.\r\nКоманда Object3 на побудову графіка...");
                    PostMessageW(g_hWndObj3, WM_COMMAND, MAKEWPARAM(ID_MSG_OBJ3_RUN, 0), (LPARAM)hWnd);
                }
                else
                {
                    g_state = STATE_WAIT_OBJ3_START;
                    UpdateStatus(hWnd, L"Стан 6: Запуск Object3.exe...");
                    if (!LaunchSiblingProcess(L"Object3.exe", hWnd))
                    {
                        g_state = STATE_IDLE;
                        MessageBoxW(hWnd, L"Не вдалося запустити Object3.exe.\nПеревірте, чи скомпільований проєкт Object3.",
                            L"Помилка", MB_ICONERROR | MB_OK);
                    }
                }
            }
            break;

        case ID_MSG_OBJ3_READY:
            g_hWndObj3 = (HWND)lParam;
            if (g_state == STATE_WAIT_OBJ3_START && g_hWndObj3 != NULL)
            {
                ArrangeChildWindows(hWnd);
                g_state = STATE_WAIT_OBJ3_DONE;
                UpdateStatus(hWnd, L"Стан 8: Отримано HWND Object3.\r\nКоманда на читання Clipboard...");
                PostMessageW(g_hWndObj3, WM_COMMAND, MAKEWPARAM(ID_MSG_OBJ3_RUN, 0), (LPARAM)hWnd);
            }
            break;

        case ID_MSG_OBJ3_DONE:
            if (g_state == STATE_WAIT_OBJ3_DONE)
            {
                ArrangeChildWindows(hWnd);
                g_state = STATE_IDLE;
                UpdateStatus(hWnd, L"Стан 0: Роботу успішно завершено.");
                SetForegroundWindow(hWnd);
            }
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
        rcClient.left += 15;
        rcClient.top += 15;
        rcClient.right -= 15;

        wchar_t infoBuf[512]{};
        swprintf_s(infoBuf,
            L"Поточні параметри (Варіант 0):\r\n"
            L"  nPoint = %ld\r\n"
            L"  xMin   = %ld\r\n"
            L"  xMax   = %ld\r\n"
            L"  yMin   = %ld\r\n"
            L"  yMax   = %ld\r\n\r\n"
            L"%s",
            g_params[0], g_params[1], g_params[2], g_params[3], g_params[4],
            g_statusText.c_str());

        DrawTextW(hdc, infoBuf, -1, &rcClient, DT_LEFT | DT_WORDBREAK);

        EndPaint(hWnd, &ps);
    }
    break;

    case WM_DESTROY:
    {
        HWND hObj2 = FindWindowW(L"OBJECT2_CLASS", NULL);
        if (hObj2) PostMessageW(hObj2, WM_CLOSE, 0, 0);

        HWND hObj3 = FindWindowW(L"OBJECT3_CLASS", NULL);
        if (hObj3) PostMessageW(hObj3, WM_CLOSE, 0, 0);

        PostQuitMessage(0);
    }
    break;

    default:
        return DefWindowProcW(hWnd, message, wParam, lParam);
    }
    return 0;
}

INT_PTR CALLBACK ParamsDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    UNREFERENCED_PARAMETER(lParam);
    switch (message)
    {
    case WM_INITDIALOG:
        SetDlgItemInt(hDlg, IDC_EDIT_NPOINT, (UINT)g_params[0], TRUE);
        SetDlgItemInt(hDlg, IDC_EDIT_XMIN, (UINT)g_params[1], TRUE);
        SetDlgItemInt(hDlg, IDC_EDIT_XMAX, (UINT)g_params[2], TRUE);
        SetDlgItemInt(hDlg, IDC_EDIT_YMIN, (UINT)g_params[3], TRUE);
        SetDlgItemInt(hDlg, IDC_EDIT_YMAX, (UINT)g_params[4], TRUE);
        return (INT_PTR)TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK)
        {
            BOOL ok1, ok2, ok3, ok4, ok5;
            long nPoint = (long)(int)GetDlgItemInt(hDlg, IDC_EDIT_NPOINT, &ok1, TRUE);
            long xMin = (long)(int)GetDlgItemInt(hDlg, IDC_EDIT_XMIN, &ok2, TRUE);
            long xMax = (long)(int)GetDlgItemInt(hDlg, IDC_EDIT_XMAX, &ok3, TRUE);
            long yMin = (long)(int)GetDlgItemInt(hDlg, IDC_EDIT_YMIN, &ok4, TRUE);
            long yMax = (long)(int)GetDlgItemInt(hDlg, IDC_EDIT_YMAX, &ok5, TRUE);

            if (!ok1 || !ok2 || !ok3 || !ok4 || !ok5)
            {
                MessageBoxW(hDlg, L"Усі поля мають містити коректні цілі числа!", L"Помилка вводу", MB_ICONWARNING | MB_OK);
                return (INT_PTR)TRUE;
            }
            if (nPoint < 2 || nPoint > 1000)
            {
                MessageBoxW(hDlg, L"Кількість точок nPoint має бути в межах від 2 до 1000.", L"Помилка вводу", MB_ICONWARNING | MB_OK);
                return (INT_PTR)TRUE;
            }
            if (xMin >= xMax || yMin >= yMax)
            {
                MessageBoxW(hDlg, L"Мінімальне значення має бути меншим за максимальне (xMin < xMax та yMin < yMax).", L"Помилка вводу", MB_ICONWARNING | MB_OK);
                return (INT_PTR)TRUE;
            }

            g_params[0] = nPoint;
            g_params[1] = xMin;
            g_params[2] = xMax;
            g_params[3] = yMin;
            g_params[4] = yMax;

            EndDialog(hDlg, IDOK);
            return (INT_PTR)TRUE;
        }
        else if (LOWORD(wParam) == IDCANCEL)
        {
            EndDialog(hDlg, IDCANCEL);
            return (INT_PTR)TRUE;
        }
        break;
    }
    return (INT_PTR)FALSE;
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