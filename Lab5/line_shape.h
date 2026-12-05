#pragma once
#include "shape.h"

class LineShape : public virtual Shape
{
public:
    const wchar_t* GetName() const override { return L"Лінія"; }
    void Show(HDC hdc) override;
    Shape* Duplicate() override { return new LineShape(); }
};