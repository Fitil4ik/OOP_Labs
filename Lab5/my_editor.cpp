#include "framework.h"
#include "Resource.h"
#include <commctrl.h>
#include <cstdio>
#include <cstring>

#include "my_editor.h"
#include "point_shape.h"
#include "line_shape.h"
#include "rect_shape.h"
#include "ellipse_shape.h"
#include "lineoo_shape.h"
#include "cube_shape.h"

MyEditor* MyEditor::p_instance = nullptr;

MyEditor* MyEditor::getInstance()
{
    if (!p_instance)
    {
        p_instance = new MyEditor();
    }
    return p_instance;
}

void MyEditor::destroyInstance()
{
    if (p_instance)
    {
        delete p_instance;
        p_instance = nullptr;
    }
}

MyEditor::MyEditor()
{
    pshape = new Shape * [MY_SHAPE_ARRAY_SIZE];
    for (int i = 0; i < MY_SHAPE_ARRAY_SIZE; i++)
    {
        pshape[i] = nullptr;
    }
    count = 0;
    selectedIndex = -1;
    pCurrentShape = nullptr;
    isDrawing = false;
    xstart = ystart = xend = yend = 0;
    hwndToolBar = NULL;
    onShapeAdded = nullptr;
    isFileStarted = false;
}

MyEditor::~MyEditor()
{
    for (int i = 0; i < count; i++)
    {
        delete pshape[i];
    }
    delete[] pshape;

    if (pCurrentShape)
    {
        delete pCurrentShape;
    }
}

void MyEditor::SetOnShapeAddedCallback(ShapeAddedCallback cb)
{
    onShapeAdded = cb;
}

void MyEditor::Start(Shape* pShape)
{
    if (pCurrentShape)
    {
        delete pCurrentShape;
    }
    pCurrentShape = pShape;
}

void MyEditor::SelectShape(int index)
{
    selectedIndex = index;
}

void MyEditor::DeleteShape(int index)
{
    if (index < 0 || index >= count) return;

    delete pshape[index];
    for (int i = index; i < count - 1; i++)
    {
        pshape[i] = pshape[i + 1];
    }
    pshape[--count] = nullptr;

    if (selectedIndex == index)
    {
        selectedIndex = -1;
    }
    else if (selectedIndex > index)
    {
        selectedIndex--;
    }

    RewriteAllToFile();
}

void MyEditor::ClearAll(bool clearFile)
{
    for (int i = 0; i < count; i++)
    {
        delete pshape[i];
        pshape[i] = nullptr;
    }
    count = 0;
    selectedIndex = -1;
    isFileStarted = false;

    if (clearFile)
    {
        RewriteAllToFile();
    }
}

void MyEditor::AppendShapeToFile(const Shape* pShape, const char* filename)
{
    if (!pShape) return;

    FILE* fout = nullptr;
    const char* mode = isFileStarted ? "at" : "wt";
    fopen_s(&fout, filename, mode);
    if (fout)
    {
        isFileStarted = true;
        char utf8Name[128] = { 0 };
        WideCharToMultiByte(CP_UTF8, 0, pShape->GetName(), -1, utf8Name, sizeof(utf8Name), NULL, NULL);

        fprintf(fout, "%s\t%ld\t%ld\t%ld\t%ld\n",
            utf8Name, pShape->GetX1(), pShape->GetY1(), pShape->GetX2(), pShape->GetY2());
        fclose(fout);
    }
}

void MyEditor::RewriteAllToFile(const char* filename)
{
    FILE* fout = nullptr;
    fopen_s(&fout, filename, "wt");
    if (fout)
    {
        for (int i = 0; i < count; i++)
        {
            if (pshape[i])
            {
                char utf8Name[128] = { 0 };
                WideCharToMultiByte(CP_UTF8, 0, pshape[i]->GetName(), -1, utf8Name, sizeof(utf8Name), NULL, NULL);

                fprintf(fout, "%s\t%ld\t%ld\t%ld\t%ld\n",
                    utf8Name, pshape[i]->GetX1(), pshape[i]->GetY1(), pshape[i]->GetX2(), pshape[i]->GetY2());
            }
        }
        fclose(fout);
    }
}

Shape* MyEditor::CreateShapeByName(const wchar_t* name)
{
    if (wcscmp(name, L"Крапка") == 0) return new PointShape();
    if (wcscmp(name, L"Лінія") == 0) return new LineShape();
    if (wcscmp(name, L"Прямокутник") == 0) return new RectShape();
    if (wcscmp(name, L"Еліпс") == 0) return new EllipseShape();
    if (wcscmp(name, L"Лінія з кружечками") == 0) return new LineOOShape();
    if (wcscmp(name, L"Куб") == 0) return new CubeShape();
    return nullptr;
}

bool MyEditor::LoadFromFile(const wchar_t* filename)
{
    FILE* fin = nullptr;
    _wfopen_s(&fin, filename, L"rt");
    if (!fin) return false;

    for (int i = 0; i < count; i++)
    {
        delete pshape[i];
        pshape[i] = nullptr;
    }
    count = 0;
    selectedIndex = -1;

    char line[256];
    while (fgets(line, sizeof(line), fin) && count < MY_SHAPE_ARRAY_SIZE)
    {
        size_t len = strlen(line);
        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
        {
            line[--len] = '\0';
        }
        if (len == 0) continue;

        char* context = nullptr;
        char* tokenName = strtok_s(line, "\t", &context);
        char* tokenX1 = strtok_s(nullptr, "\t", &context);
        char* tokenY1 = strtok_s(nullptr, "\t", &context);
        char* tokenX2 = strtok_s(nullptr, "\t", &context);
        char* tokenY2 = strtok_s(nullptr, "\t", &context);

        if (tokenName && tokenX1 && tokenY1 && tokenX2 && tokenY2)
        {
            wchar_t wName[128] = { 0 };
            MultiByteToWideChar(CP_UTF8, 0, tokenName, -1, wName, 128);

            Shape* pNew = CreateShapeByName(wName);
            if (pNew)
            {
                long x1 = atol(tokenX1);
                long y1 = atol(tokenY1);
                long x2 = atol(tokenX2);
                long y2 = atol(tokenY2);

                pNew->Set(x1, y1, x2, y2);
                pshape[count++] = pNew;

                if (onShapeAdded)
                {
                    onShapeAdded(pNew->GetName(), x1, y1, x2, y2);
                }
            }
        }
    }

    fclose(fin);
    if (count > 0)
    {
        isFileStarted = true;
        RewriteAllToFile();
    }
    return count > 0;
}

void MyEditor::OnLBdown(HWND hWnd)
{
    if (!pCurrentShape) return;

    POINT pt;
    GetCursorPos(&pt);
    ScreenToClient(hWnd, &pt);

    xstart = xend = pt.x;
    ystart = yend = pt.y;
    isDrawing = true;
}

void MyEditor::OnMouseMove(HWND hWnd)
{
    if (!isDrawing || !pCurrentShape) return;

    HDC hdc = GetDC(hWnd);

    pCurrentShape->Set(xstart, ystart, xend, yend);
    pCurrentShape->ShowRubber(hdc);

    POINT pt;
    GetCursorPos(&pt);
    ScreenToClient(hWnd, &pt);
    xend = pt.x;
    yend = pt.y;

    pCurrentShape->Set(xstart, ystart, xend, yend);
    pCurrentShape->ShowRubber(hdc);

    ReleaseDC(hWnd, hdc);
}

void MyEditor::OnLBup(HWND hWnd)
{
    if (!isDrawing || !pCurrentShape) return;

    isDrawing = false;

    POINT pt;
    GetCursorPos(&pt);
    ScreenToClient(hWnd, &pt);
    xend = pt.x;
    yend = pt.y;

    if (count < MY_SHAPE_ARRAY_SIZE)
    {
        Shape* pNewShape = pCurrentShape->Duplicate();
        pNewShape->Set(xstart, ystart, xend, yend);
        pshape[count++] = pNewShape;

        AppendShapeToFile(pNewShape);

        if (onShapeAdded)
        {
            onShapeAdded(pNewShape->GetName(), xstart, ystart, xend, yend);
        }
    }

    InvalidateRect(hWnd, NULL, TRUE);
}

void MyEditor::OnPaint(HWND hWnd, HDC hdc)
{
    for (int i = 0; i < count; i++)
    {
        if (pshape[i])
        {
            if (i == selectedIndex)
            {
                pshape[i]->ShowSelected(hdc);
            }
            else
            {
                pshape[i]->Show(hdc);
            }
        }
    }
}

void MyEditor::OnCreate(HWND hWnd, HINSTANCE hInst)
{
    TBBUTTON tbb[6];
    ZeroMemory(tbb, sizeof(tbb));

    int commands[6] = { IDM_POINT, IDM_LINE, IDM_RECT, IDM_ELLIPSE, IDM_LINEOO, IDM_CUBE };

    for (int i = 0; i < 6; i++)
    {
        tbb[i].iBitmap = i;
        tbb[i].fsState = TBSTATE_ENABLED;
        tbb[i].fsStyle = TBSTYLE_BUTTON;
        tbb[i].idCommand = commands[i];
    }

    hwndToolBar = CreateToolbarEx(hWnd,
        WS_CHILD | WS_VISIBLE | WS_BORDER | WS_CLIPSIBLINGS | CCS_TOP | TBSTYLE_TOOLTIPS,
        1, 6, hInst, IDB_TOOLBAR1, tbb, 6,
        24, 24, 24, 24, sizeof(TBBUTTON));
}

void MyEditor::OnSize(HWND hWnd)
{
    RECT rc, rw;
    if (hwndToolBar)
    {
        GetClientRect(hWnd, &rc);
        GetWindowRect(hwndToolBar, &rw);
        MoveWindow(hwndToolBar, 0, 0, rc.right - rc.left, rw.bottom - rw.top, FALSE);
    }
}

void MyEditor::OnNotify(HWND hWnd, LPARAM lParam)
{
    LPNMHDR pnmh = (LPNMHDR)lParam;
    if (pnmh->code == TTN_NEEDTEXT)
    {
        LPTOOLTIPTEXT lpttt = (LPTOOLTIPTEXT)lParam;
        switch (lpttt->hdr.idFrom)
        {
        case IDM_POINT:
            lstrcpy(lpttt->szText, L"Крапка");
            break;
        case IDM_LINE:
            lstrcpy(lpttt->szText, L"Лінія");
            break;
        case IDM_RECT:
            lstrcpy(lpttt->szText, L"Прямокутник");
            break;
        case IDM_ELLIPSE:
            lstrcpy(lpttt->szText, L"Еліпс");
            break;
        case IDM_LINEOO:
            lstrcpy(lpttt->szText, L"Лінія з кружечками");
            break;
        case IDM_CUBE:
            lstrcpy(lpttt->szText, L"Куб");
            break;
        }
    }
}