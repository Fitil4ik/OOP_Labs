#include "framework.h"
#include "my_table.h"
#include "my_table.rh"
#include <cstdio>

MyTable::MyTable()
{
    hWndDialog = NULL;
    hWndParent = NULL;
    hInst = NULL;
    onSelectCallback = nullptr;
    onDeleteCallback = nullptr;
}

MyTable::~MyTable()
{
    Close();
}

void MyTable::Init(HINSTANCE hInstance, HWND hParent)
{
    hInst = hInstance;
    hWndParent = hParent;
}

void MyTable::Toggle()
{
    if (hWndDialog != NULL)
    {
        Close();
    }
    else
    {
        hWndDialog = CreateDialogParamW(
            hInst,
            MAKEINTRESOURCEW(IDD_TABLE_DIALOG),
            hWndParent,
            DlgProc,
            reinterpret_cast<LPARAM>(this)
        );
        if (hWndDialog)
        {
            ShowWindow(hWndDialog, SW_SHOW);
        }
    }
}

void MyTable::Close()
{
    if (hWndDialog != NULL)
    {
        DestroyWindow(hWndDialog);
        hWndDialog = NULL;
    }
}

bool MyTable::IsOpen() const
{
    return hWndDialog != NULL;
}

void MyTable::Add(const wchar_t* name, long x1, long y1, long x2, long y2)
{
    wchar_t buffer[256];
    swprintf_s(buffer, L"%s\t%ld\t%ld\t%ld\t%ld", name, x1, y1, x2, y2);
    rows.push_back(buffer);

    if (hWndDialog != NULL)
    {
        LRESULT idx = SendDlgItemMessageW(hWndDialog, IDC_LIST_OBJECTS, LB_ADDSTRING, 0, (LPARAM)buffer);
        SendDlgItemMessageW(hWndDialog, IDC_LIST_OBJECTS, LB_SETCURSEL, idx, 0);
    }
}

void MyTable::RemoveRow(int index)
{
    if (index < 0 || index >= static_cast<int>(rows.size())) return;

    rows.erase(rows.begin() + index);

    if (hWndDialog != NULL)
    {
        SendDlgItemMessageW(hWndDialog, IDC_LIST_OBJECTS, LB_DELETESTRING, index, 0);
    }
}

void MyTable::Clear()
{
    rows.clear();

    if (hWndDialog != NULL)
    {
        SendDlgItemMessageW(hWndDialog, IDC_LIST_OBJECTS, LB_RESETCONTENT, 0, 0);
    }
}

void MyTable::SetOnSelectCallback(TableEventCallback cb)
{
    onSelectCallback = cb;
}

void MyTable::SetOnDeleteCallback(TableEventCallback cb)
{
    onDeleteCallback = cb;
}

INT_PTR CALLBACK MyTable::DlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam)
{
    MyTable* pThis = reinterpret_cast<MyTable*>(GetWindowLongPtrW(hDlg, GWLP_USERDATA));

    switch (message)
    {
    case WM_INITDIALOG:
    {
        pThis = reinterpret_cast<MyTable*>(lParam);
        SetWindowLongPtrW(hDlg, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));

        int tabStops[4] = { 92, 127, 162, 197 };
        SendDlgItemMessageW(hDlg, IDC_LIST_OBJECTS, LB_SETTABSTOPS, 4, (LPARAM)tabStops);

        if (pThis)
        {
            for (const auto& row : pThis->rows)
            {
                SendDlgItemMessageW(hDlg, IDC_LIST_OBJECTS, LB_ADDSTRING, 0, (LPARAM)row.c_str());
            }
        }
        return (INT_PTR)TRUE;
    }

    case WM_COMMAND:
    {
        int wmId = LOWORD(wParam);
        int wmEvent = HIWORD(wParam);

        if (wmId == IDC_LIST_OBJECTS && wmEvent == LBN_SELCHANGE)
        {
            if (pThis && pThis->onSelectCallback)
            {
                int sel = (int)SendDlgItemMessageW(hDlg, IDC_LIST_OBJECTS, LB_GETCURSEL, 0, 0);
                pThis->onSelectCallback(sel);
            }
            return (INT_PTR)TRUE;
        }

        if (wmId == IDC_BTN_DELETE)
        {
            if (pThis)
            {
                int sel = (int)SendDlgItemMessageW(hDlg, IDC_LIST_OBJECTS, LB_GETCURSEL, 0, 0);
                if (sel != LB_ERR)
                {
                    pThis->RemoveRow(sel);
                    if (pThis->onDeleteCallback)
                    {
                        pThis->onDeleteCallback(sel);
                    }
                }
            }
            return (INT_PTR)TRUE;
        }

        if (wmId == IDC_BTN_CLOSE || wmId == IDCANCEL)
        {
            DestroyWindow(hDlg);
            return (INT_PTR)TRUE;
        }
        break;
    }

    case WM_CLOSE:
        DestroyWindow(hDlg);
        return (INT_PTR)TRUE;

    case WM_DESTROY:
        if (pThis)
        {
            pThis->hWndDialog = NULL;
            if (pThis->onSelectCallback)
            {
                pThis->onSelectCallback(-1);
            }
        }
        return (INT_PTR)TRUE;
    }

    return (INT_PTR)FALSE;
}