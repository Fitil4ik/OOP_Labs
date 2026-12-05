#include "framework.h"
#include "point_shape.h"

void PointShape::Show(HDC hdc)
{
    SetPixel(hdc, xs1, ys1, RGB(0, 0, 0));
    SetPixel(hdc, xs1 + 1, ys1, RGB(0, 0, 0));
    SetPixel(hdc, xs1, ys1 + 1, RGB(0, 0, 0));
    SetPixel(hdc, xs1 + 1, ys1 + 1, RGB(0, 0, 0));
}

void PointShape::ShowSelected(HDC hdc)
{
    HPEN hPen = CreatePen(PS_SOLID, 2, RGB(255, 0, 0));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));

    Ellipse(hdc, xs1 - 5, ys1 - 5, xs1 + 6, ys1 + 6);

    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hPen);
}