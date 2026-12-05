// Lab5.cpp : Defines the entry point for the application.
//

#include "framework.h"
#include "Lab5.h"
#include <commctrl.h>
#include <commdlg.h>

#include "my_editor.h"
#include "my_table.h"
#include "point_shape.h"
#include "line_shape.h"
#include "rect_shape.h"
#include "ellipse_shape.h"
#include "lineoo_shape.h"
#include "cube_shape.h"

#pragma comment(lib, "comctl32.lib")

#define MAX_LOADSTRING 100

// Global Variables:
HINSTANCE hInst;                                // current instance
WCHAR szTitle[MAX_LOADSTRING];                  // The title bar text
WCHAR szWindowClass[MAX_LOADSTRING];            // the main window class name
HWND hWndMain = NULL;
MyTable table;

void OnShapeAddedHandler(const wchar_t* name, long x1, long y1, long x2, long y2)
{
    table.Add(name, x1, y1, x2, y2);
}

void OnTableSelectHandler(int index)
{
    MyEditor::getInstance()->SelectShape(index);
    if (hWndMain)
    {
        InvalidateRect(hWndMain, NULL, TRUE);
    }
}

void OnTableDeleteHandler(int index)
{
    MyEditor::getInstance()->DeleteShape(index);
    if (hWndMain)
    {
        InvalidateRect(hWndMain, NULL, TRUE);
    }
}

// Forward declarations of functions included in this code module:
ATOM                MyRegisterClass(HINSTANCE hInstance);
BOOL                InitInstance(HINSTANCE, int);
LRESULT CALLBACK    WndProc(HWND, UINT, WPARAM, LPARAM);
INT_PTR CALLBACK    About(HWND, UINT, WPARAM, LPARAM);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR    lpCmdLine,
    _In_ int       nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    // TODO: Place code here.
    InitCommonControls();

    // Initialize global strings
    LoadStringW(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
    LoadStringW(hInstance, IDC_LAB5, szWindowClass, MAX_LOADSTRING);
    MyRegisterClass(hInstance);

    // Perform application initialization:
    if (!InitInstance(hInstance, nCmdShow))
    {
        return FALSE;
    }

    HACCEL hAccelTable = LoadAccelerators(hInstance, MAKEINTRESOURCE(IDC_LAB5));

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
    wcex.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_LAB5));
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = MAKEINTRESOURCEW(IDC_LAB5);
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

    HWND hWnd = CreateWindowW(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, 0, CW_USEDEFAULT, 0, nullptr, nullptr, hInstance, nullptr);

    if (!hWnd)
    {
        return FALSE;
    }

    hWndMain = hWnd;

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    return TRUE;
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
    {
        MyEditor* ped = MyEditor::getInstance();
        ped->OnCreate(hWnd, hInst);
        ped->SetOnShapeAddedCallback(OnShapeAddedHandler);

        table.Init(hInst, hWnd);
        table.SetOnSelectCallback(OnTableSelectHandler);
        table.SetOnDeleteCallback(OnTableDeleteHandler);
    }
    break;

    case WM_SIZE:
        MyEditor::getInstance()->OnSize(hWnd);
        break;

    case WM_NOTIFY:
        MyEditor::getInstance()->OnNotify(hWnd, lParam);
        break;

    case WM_LBUTTONDOWN:
        MyEditor::getInstance()->OnLBdown(hWnd);
        break;

    case WM_LBUTTONUP:
        MyEditor::getInstance()->OnLBup(hWnd);
        break;

    case WM_MOUSEMOVE:
        MyEditor::getInstance()->OnMouseMove(hWnd);
        break;

    case WM_COMMAND:
    {
        int wmId = LOWORD(wParam);
        // Parse the menu selections:
        switch (wmId)
        {
        case IDM_POINT:
            MyEditor::getInstance()->Start(new PointShape());
            SetWindowTextW(hWnd, L"Крапка");
            break;
        case IDM_LINE:
            MyEditor::getInstance()->Start(new LineShape());
            SetWindowTextW(hWnd, L"Лінія");
            break;
        case IDM_RECT:
            MyEditor::getInstance()->Start(new RectShape());
            SetWindowTextW(hWnd, L"Прямокутник");
            break;
        case IDM_ELLIPSE:
            MyEditor::getInstance()->Start(new EllipseShape());
            SetWindowTextW(hWnd, L"Еліпс");
            break;
        case IDM_LINEOO:
            MyEditor::getInstance()->Start(new LineOOShape());
            SetWindowTextW(hWnd, L"Лінія з кружечками");
            break;
        case IDM_CUBE:
            MyEditor::getInstance()->Start(new CubeShape());
            SetWindowTextW(hWnd, L"Куб");
            break;
        case IDM_TABLE:
            table.Toggle();
            break;
        case IDM_LOAD:
        {
            wchar_t filePath[MAX_PATH] = L"objects.txt";
            OPENFILENAMEW ofn = { 0 };
            ofn.lStructSize = sizeof(ofn);
            ofn.hwndOwner = hWnd;
            ofn.lpstrFilter = L"Текстові файли (*.txt)\0*.txt\0Усі файли (*.*)\0*.*\0";
            ofn.lpstrFile = filePath;
            ofn.nMaxFile = MAX_PATH;
            ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
            ofn.lpstrDefExt = L"txt";

            if (GetOpenFileNameW(&ofn))
            {
                table.Clear();
                if (MyEditor::getInstance()->LoadFromFile(filePath))
                {
                    InvalidateRect(hWnd, NULL, TRUE);
                }
                else
                {
                    MessageBoxW(hWnd, L"Файл порожній або не містить коректних даних.", L"Завантаження", MB_OK | MB_ICONINFORMATION);
                }
            }
        }
        break;
        case IDM_CLEAR:
            table.Clear();
            MyEditor::getInstance()->ClearAll(true);
            InvalidateRect(hWnd, NULL, TRUE);
            break;
        case IDM_ABOUT:
            DialogBox(hInst, MAKEINTRESOURCE(IDD_ABOUTBOX), hWnd, About);
            break;
        case IDM_EXIT:
            DestroyWindow(hWnd);
            break;
        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
        }
    }
    break;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        // TODO: Add any drawing code here...
        MyEditor::getInstance()->OnPaint(hWnd, hdc);
        EndPaint(hWnd, &ps);
    }
    break;

    case WM_DESTROY:
        table.Close();
        MyEditor::destroyInstance();
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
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