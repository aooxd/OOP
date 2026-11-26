#define NOMINMAX
#include "Shape.h"
#include <algorithm>
#include <cstdlib>

namespace {

const COLORREF kBlack = RGB(0, 0, 0);
const COLORREF kFill  = RGB(135, 206, 235);   

class Selected {
public:
    Selected(HDC dc, HGDIOBJ obj, bool destroy)
        : dc_(dc), old_(SelectObject(dc, obj)), own_(destroy ? obj : nullptr) {}
    ~Selected() {
        SelectObject(dc_, old_);
        if (own_) DeleteObject(own_);
    }
    Selected(const Selected&) = delete;
    Selected& operator=(const Selected&) = delete;
private:
    HDC     dc_;
    HGDIOBJ old_;
    HGDIOBJ own_;
};

}

void PointShape::Show(HDC hdc) const {
    Selected pen(hdc, CreatePen(PS_SOLID, 1, kBlack), true);
    Selected brush(hdc, CreateSolidBrush(kBlack), true);
    Rectangle(hdc, x1 - 1, y1 - 1, x1 + 2, y1 + 2);
}

void PointShape::Trace(HDC) const {
}

void LineShape::Show(HDC hdc) const {
    Selected pen(hdc, CreatePen(PS_SOLID, 1, kBlack), true);
    Trace(hdc);
}

void LineShape::Trace(HDC hdc) const {
    MoveToEx(hdc, x1, y1, nullptr);
    LineTo(hdc, x2, y2);
}

void RectShape::Show(HDC hdc) const {
    Selected pen(hdc, CreatePen(PS_SOLID, 1, kBlack), true);
    Selected brush(hdc, GetStockObject(NULL_BRUSH), false);
    Trace(hdc);
}

void RectShape::Trace(HDC hdc) const {
    const long dx = std::labs(x2 - x1);
    const long dy = std::labs(y2 - y1);
    Rectangle(hdc, x1 - dx, y1 - dy, x1 + dx, y1 + dy);
}

void EllipseShape::Show(HDC hdc) const {
    Selected pen(hdc, CreatePen(PS_SOLID, 1, kBlack), true);
    Selected brush(hdc, CreateSolidBrush(kFill), true);
    Trace(hdc);
}

void EllipseShape::Trace(HDC hdc) const {
    Ellipse(hdc, (std::min)(x1, x2), (std::min)(y1, y2),
                 (std::max)(x1, x2), (std::max)(y1, y2));
}