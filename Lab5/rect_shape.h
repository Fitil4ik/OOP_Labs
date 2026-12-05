#pragma once
#include "shape.h"

class RectShape : public virtual Shape
{
protected:
    bool isFilled = true;
public:
    const wchar_t* GetName() const override { return L"Прямокутник"; }
    void Show(HDC hdc) override;
    Shape* Duplicate() override { return new RectShape(); }
};