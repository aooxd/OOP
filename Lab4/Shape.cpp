#define NOMINMAX
#include "Shape.h"
#include <algorithm>
#include <cstdlib>

namespace {

const COLORREF kBlack      = RGB(0, 0, 0);
const COLORREF kFill       = RGB(135, 206, 235);  
const COLORREF kLineOColor = RGB(200, 0, 0);      
const COLORREF kCircleFill = RGB(255, 215, 0);    
const COLORREF kCubeColor  = RGB(0, 0, 160);      
const long     kCircleR    = 6;                   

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

void LineShape::DrawSegment(HDC hdc, long xa, long ya, long xb, long yb) const {
    MoveToEx(hdc, xa, ya, nullptr);
    LineTo(hdc, xb, yb);
}

void LineShape::Show(HDC hdc) const {
    Selected pen(hdc, CreatePen(PS_SOLID, 1, kBlack), true);
    Trace(hdc);
}

void LineShape::Trace(HDC hdc) const {
    DrawSegment(hdc, x1, y1, x2, y2);
}

void RectShape::DrawRect(HDC hdc, long l, long t, long r, long b) const {
    Rectangle(hdc, l, t, r, b);
}

void RectShape::Show(HDC hdc) const {
    Selected pen(hdc, CreatePen(PS_SOLID, 1, kBlack), true);
    Selected brush(hdc, GetStockObject(NULL_BRUSH), false);
    Trace(hdc);
}

void RectShape::Trace(HDC hdc) const {
    const long dx = std::labs(x2 - x1);
    const long dy = std::labs(y2 - y1);
    DrawRect(hdc, x1 - dx, y1 - dy, x1 + dx, y1 + dy);
}

void EllipseShape::DrawEllipse(HDC hdc, long l, long t, long r, long b) const {
    Ellipse(hdc, l, t, r, b);
}

void EllipseShape::Show(HDC hdc) const {
    Selected pen(hdc, CreatePen(PS_SOLID, 1, kBlack), true);
    Selected brush(hdc, CreateSolidBrush(kFill), true);
    Trace(hdc);
}

void EllipseShape::Trace(HDC hdc) const {
    DrawEllipse(hdc, (std::min)(x1, x2), (std::min)(y1, y2),
                     (std::max)(x1, x2), (std::max)(y1, y2));
}

void LineOShape::Show(HDC hdc) const {
    Selected pen(hdc, CreatePen(PS_SOLID, 1, kLineOColor), true);
    Selected brush(hdc, CreateSolidBrush(kCircleFill), true);
    Trace(hdc);
}

void LineOShape::Trace(HDC hdc) const {
    DrawSegment(hdc, x1, y1, x2, y2);                                   
    DrawEllipse(hdc, x1 - kCircleR, y1 - kCircleR, x1 + kCircleR, y1 + kCircleR); 
    DrawEllipse(hdc, x2 - kCircleR, y2 - kCircleR, x2 + kCircleR, y2 + kCircleR);
}

void CubeShape::Show(HDC hdc) const {
    Selected pen(hdc, CreatePen(PS_SOLID, 1, kCubeColor), true);
    Selected brush(hdc, GetStockObject(NULL_BRUSH), false);
    Trace(hdc);
}

void CubeShape::Trace(HDC hdc) const {
    const long l = (std::min)(x1, x2), r = (std::max)(x1, x2);
    const long t = (std::min)(y1, y2), b = (std::max)(y1, y2);
    const long d = (std::min)(r - l, b - t) / 3;       

    DrawRect(hdc, l, t + d, r - d, b);                 
    DrawRect(hdc, l + d, t, r, b - d);                 
    DrawSegment(hdc, l,     t + d, l + d, t);          
    DrawSegment(hdc, r - d, t + d, r,     t);
    DrawSegment(hdc, l,     b,     l + d, b - d);
    DrawSegment(hdc, r - d, b,     r,     b - d);
}
