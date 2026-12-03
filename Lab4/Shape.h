#ifndef SHAPE_H
#define SHAPE_H

#include <windows.h>

class Shape {
protected:
    long x1, y1, x2, y2;

public:
    Shape() : x1(0), y1(0), x2(0), y2(0) {}
    virtual ~Shape() {}

    void Begin(long x, long y)  { x1 = x2 = x; y1 = y2 = y; }
    void SetEnd(long x, long y) { x2 = x; y2 = y; }

    virtual void Show(HDC hdc) const = 0;    
    virtual void Trace(HDC hdc) const = 0;   
};

class PointShape : public Shape {
public:
    void Show(HDC hdc) const override;
    void Trace(HDC hdc) const override;
};

class LineShape : public virtual Shape {
public:
    void Show(HDC hdc) const override;
    void Trace(HDC hdc) const override;
protected:
    void DrawSegment(HDC hdc, long xa, long ya, long xb, long yb) const;
};

class RectShape : public virtual Shape {     
public:
    void Show(HDC hdc) const override;
    void Trace(HDC hdc) const override;
protected:
    void DrawRect(HDC hdc, long l, long t, long r, long b) const;
};

class EllipseShape : public virtual Shape {  
public:
    void Show(HDC hdc) const override;
    void Trace(HDC hdc) const override;
protected:
    void DrawEllipse(HDC hdc, long l, long t, long r, long b) const;
};

class LineOShape : public LineShape, public EllipseShape {   
public:
    void Show(HDC hdc) const override;
    void Trace(HDC hdc) const override;
};

class CubeShape : public RectShape, public LineShape {      
public:
    void Show(HDC hdc) const override;
    void Trace(HDC hdc) const override;
};

#endif
