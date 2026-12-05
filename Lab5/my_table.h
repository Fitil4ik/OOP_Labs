#pragma once
#include "framework.h"
#include <vector>
#include <string>

typedef void (*TableEventCallback)(int index);

class MyTable
{
private:
    HWND hWndDialog;
    HWND hWndParent;
    HINSTANCE hInst;
    std::vector<std::wstring> rows;

    TableEventCallback onSelectCallback;
    TableEventCallback onDeleteCallback;

    static INT_PTR CALLBACK DlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam);

public:
    MyTable();
    ~MyTable();

    void Init(HINSTANCE hInstance, HWND hParent);
    void Toggle();
    void Close();
    bool IsOpen() const;

    void Add(const wchar_t* name, long x1, long y1, long x2, long y2);
    void RemoveRow(int index);
    void Clear();

    void SetOnSelectCallback(TableEventCallback cb);
    void SetOnDeleteCallback(TableEventCallback cb);
};