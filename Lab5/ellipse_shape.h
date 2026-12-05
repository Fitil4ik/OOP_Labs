#pragma once
#include "shape.h"

class EllipseShape : public virtual Shape
{
public:
    const wchar_t* GetName() const override { return L"Еліпс"; }
    void Show(HDC hdc) override;
    Shape* Duplicate() override { return new EllipseShape(); }
};