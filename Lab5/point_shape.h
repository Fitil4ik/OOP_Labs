#pragma once
#include "shape.h"

class PointShape : public Shape
{
public:
    const wchar_t* GetName() const override { return L"Крапка"; }
    void Show(HDC hdc) override;
    void ShowSelected(HDC hdc) override;
    Shape* Duplicate() override { return new PointShape(); }
};