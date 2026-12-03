#define NOMINMAX
#include "Shape.h"
#include <algorithm>
#include <cstdlib>
#include <cstring>

namespace {

const COLORREF kBlack   = RGB(0, 0, 0);
const COLORREF kFill    = RGB(135, 206, 235);  
const long     kCircleR = 6;                  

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

void PointShape::Show(HDC hdc) {
    Selected pen(hdc, CreatePen(PS_SOLID, 1, kBlack), true);
    Selected brush(hdc, CreateSolidBrush(kBlack), true);
    Rectangle(hdc, x1 - 1, y1 - 1, x1 + 2, y1 + 2);
}

void PointShape::Trace(HDC) const {
}

void PointShape::Highlight(HDC hdc) const {      
    Ellipse(hdc, x1 - 5, y1 - 5, x1 + 6, y1 + 6);
}

// ---------- Лінія ----------
void LineShape::DrawSegment(HDC hdc, long xa, long ya, long xb, long yb) const {
    MoveToEx(hdc, xa, ya, nullptr);
    LineTo(hdc, xb, yb);
}

void LineShape::Show(HDC hdc) {
    Selected pen(hdc, CreatePen(PS_SOLID, 1, kBlack), true);
    LineShape::Trace(hdc);     
}

void LineShape::Trace(HDC hdc) const {
    DrawSegment(hdc, x1, y1, x2, y2);
}

void RectShape::DrawRect(HDC hdc, long l, long t, long r, long b) const {
    Rectangle(hdc, l, t, r, b);
}

void RectShape::Show(HDC hdc) {
    Selected pen(hdc, CreatePen(PS_SOLID, 1, kBlack), true);
    Selected brush(hdc, GetStockObject(NULL_BRUSH), false);
    RectShape::Trace(hdc);
}

void RectShape::Trace(HDC hdc) const {
    const long dx = std::labs(x2 - x1);
    const long dy = std::labs(y2 - y1);
    DrawRect(hdc, x1 - dx, y1 - dy, x1 + dx, y1 + dy);
}

void EllipseShape::DrawEllipse(HDC hdc, long l, long t, long r, long b) const {
    Ellipse(hdc, l, t, r, b);
}

void EllipseShape::Show(HDC hdc) {
    Selected pen(hdc, CreatePen(PS_SOLID, 1, kBlack), true);
    Selected brush(hdc, CreateSolidBrush(kFill), true);
    EllipseShape::Trace(hdc);
}

void EllipseShape::Trace(HDC hdc) const {
    DrawEllipse(hdc, (std::min)(x1, x2), (std::min)(y1, y2),
                     (std::max)(x1, x2), (std::max)(y1, y2));
}

void LineOShape::Show(HDC hdc) {
    const long ax = x1, ay = y1, bx = x2, by = y2;      

    LineShape::Show(hdc);                            

    SetCoords(ax - kCircleR, ay - kCircleR, ax + kCircleR, ay + kCircleR);
    EllipseShape::Show(hdc);                            
    SetCoords(bx - kCircleR, by - kCircleR, bx + kCircleR, by + kCircleR);
    EllipseShape::Show(hdc);                            

    SetCoords(ax, ay, bx, by);                          
}

void LineOShape::Trace(HDC hdc) const {
    DrawSegment(hdc, x1, y1, x2, y2);
    DrawEllipse(hdc, x1 - kCircleR, y1 - kCircleR, x1 + kCircleR, y1 + kCircleR);
    DrawEllipse(hdc, x2 - kCircleR, y2 - kCircleR, x2 + kCircleR, y2 + kCircleR);
}

void CubeShape::Show(HDC hdc) {
    const long ax = x1, ay = y1, bx = x2, by = y2;
    const long l = (std::min)(ax, bx), r = (std::max)(ax, bx);
    const long t = (std::min)(ay, by), b = (std::max)(ay, by);
    const long d = (std::min)(r - l, b - t) / 3;        

    auto face = [this, hdc](long fl, long ft, long fr, long fb) {
        SetCoords((fl + fr) / 2, (ft + fb) / 2, fr, fb);
        RectShape::Show(hdc);                          
    };
    auto edge = [this, hdc](long xa, long ya, long xb, long yb) {
        SetCoords(xa, ya, xb, yb);
        LineShape::Show(hdc);                           
    };

    face(l,     t + d, r - d, b);                       
    face(l + d, t,     r,     b - d);                  
    edge(l,     t + d, l + d, t);
    edge(r - d, t + d, r,     t);
    edge(l,     b,     l + d, b - d);
    edge(r - d, b,     r,     b - d);

    SetCoords(ax, ay, bx, by);                         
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

const wchar_t* PointShape::Name() const { return L"Крапка"; }
const char*    PointShape::Id() const   { return "Point"; }
const wchar_t* LineShape::Name() const { return L"Лінія"; }
const char*    LineShape::Id() const   { return "Line"; }
const wchar_t* RectShape::Name() const { return L"Прямокутник"; }
const char*    RectShape::Id() const   { return "Rect"; }
const wchar_t* EllipseShape::Name() const { return L"Еліпс"; }
const char*    EllipseShape::Id() const   { return "Ellipse"; }
const wchar_t* LineOShape::Name() const { return L"Лінія з кружечками"; }
const char*    LineOShape::Id() const   { return "LineO"; }
const wchar_t* CubeShape::Name() const { return L"Каркас куба"; }
const char*    CubeShape::Id() const   { return "Cube"; }

namespace {

template <class T> Shape* Make() { return new T; }

Shape* (* const kMakers[])() = {
    Make<PointShape>, Make<LineShape>, Make<RectShape>,
    Make<EllipseShape>, Make<LineOShape>, Make<CubeShape>,
};

}

int ShapeTypeCount() {
    return static_cast<int>(sizeof(kMakers) / sizeof(kMakers[0]));
}

Shape* MakeShape(int type) {
    return (type >= 0 && type < ShapeTypeCount()) ? kMakers[type]() : nullptr;
}

Shape* MakeShapeById(const char* id) {
    for (int i = 0; i < ShapeTypeCount(); ++i) {
        Shape* s = kMakers[i]();
        if (std::strcmp(s->Id(), id) == 0) return s;
        delete s;
    }
    return nullptr;
}
