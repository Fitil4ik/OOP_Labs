#pragma once
#include <windows.h>

class Shape
{
protected:
    long xs1, ys1, xs2, ys2;
public:
    virtual ~Shape() {}
    void Set(long x1, long y1, long x2, long y2);
    long GetX1() const { return xs1; }
    long GetY1() const { return ys1; }
    long GetX2() const { return xs2; }
    long GetY2() const { return ys2; }

    virtual const wchar_t* GetName() const = 0;
    virtual void Show(HDC hdc) = 0;
    virtual void ShowSelected(HDC hdc);
    virtual void ShowRubber(HDC hdc);
    virtual Shape* Duplicate() = 0;
};