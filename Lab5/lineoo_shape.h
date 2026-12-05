#pragma once
#include "line_shape.h"
#include "ellipse_shape.h"

class LineOOShape : public LineShape, public EllipseShape
{
public:
    const wchar_t* GetName() const override { return L"Лінія з кружечками"; }
    void Show(HDC hdc) override;
    Shape* Duplicate() override { return new LineOOShape(); }
};