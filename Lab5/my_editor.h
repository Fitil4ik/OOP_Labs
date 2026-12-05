#pragma once
#include "shape.h"

#define MY_SHAPE_ARRAY_SIZE 116

typedef void (*ShapeAddedCallback)(const wchar_t* name, long x1, long y1, long x2, long y2);

class MyEditor
{
private:
    static MyEditor* p_instance;

    Shape** pshape;
    int count;
    int selectedIndex;
    Shape* pCurrentShape;
    long xstart, ystart, xend, yend;
    bool isDrawing;
    bool isFileStarted;
    HWND hwndToolBar;
    ShapeAddedCallback onShapeAdded;

    MyEditor();
    MyEditor(const MyEditor&) = delete;
    MyEditor& operator=(const MyEditor&) = delete;
    ~MyEditor();

    void AppendShapeToFile(const Shape* pShape, const char* filename = "objects.txt");
    void RewriteAllToFile(const char* filename = "objects.txt");
    Shape* CreateShapeByName(const wchar_t* name);

public:
    static MyEditor* getInstance();
    static void destroyInstance();

    void SetOnShapeAddedCallback(ShapeAddedCallback cb);
    void Start(Shape* pShape);
    void SelectShape(int index);
    void DeleteShape(int index);
    void ClearAll(bool clearFile = false);
    bool LoadFromFile(const wchar_t* filename = L"objects.txt");

    void OnLBdown(HWND hWnd);
    void OnLBup(HWND hWnd);
    void OnMouseMove(HWND hWnd);
    void OnPaint(HWND hWnd, HDC hdc);

    void OnCreate(HWND hWnd, HINSTANCE hInst);
    void OnSize(HWND hWnd);
    void OnNotify(HWND hWnd, LPARAM lParam);
};