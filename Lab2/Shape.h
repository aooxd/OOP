#ifndef SHAPE_H
#define SHAPE_H

#include <windows.h>

class Shape {
protected:
    long x1, y1, x2, y2;          

public:
    Shape() : x1(0), y1(0), x2(0), y2(0) {}
    virtual ~Shape() {}

    void Begin(long x, long y) { x1 = x2 = x; y1 = y2 = y; }   
    void SetEnd(long x, long y) { x2 = x; y2 = y; }            

    virtual void Show(HDC hdc) const = 0;
    virtual void Trace(HDC hdc) const = 0;
};

class PointShape : public Shape {
public:
    void Show(HDC hdc) const override;
    void Trace(HDC hdc) const override;
};

class LineShape : public Shape {
public:
    void Show(HDC hdc) const override;
    void Trace(HDC hdc) const override;
};

class RectShape : public Shape {
public:
    void Show(HDC hdc) const override;
    void Trace(HDC hdc) const override;
};

class EllipseShape : public Shape {
public:
    void Show(HDC hdc) const override;
    void Trace(HDC hdc) const override;
};

#endif