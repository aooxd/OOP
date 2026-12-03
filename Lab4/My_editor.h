#ifndef MY_EDITOR_H
#define MY_EDITOR_H

#include <windows.h>
#include "Shape.h"

enum ShapeType { ST_POINT, ST_LINE, ST_RECT, ST_ELLIPSE, ST_LINEO, ST_CUBE };

class MyEditor {
public:
    static constexpr int kJournalNo = 3;                 
    static constexpr int kMaxShapes = kJournalNo + 100;  

    MyEditor();
    ~MyEditor();

    void      SetType(ShapeType t) { currentType = t; }
    ShapeType GetType() const      { return currentType; }
    void      UpdateTitle(HWND hWnd) const;   

    void OnLButtonDown(HWND hWnd, LPARAM lParam);
    void OnMouseMove(HWND hWnd, LPARAM lParam);
    void OnLButtonUp(HWND hWnd, LPARAM lParam);
    void OnCaptureChanged(HWND hWnd);
    void OnPaint(HWND hWnd);

private:
    MyEditor(const MyEditor&) = delete;
    MyEditor& operator=(const MyEditor&) = delete;

    Shape* CreateShape() const;
    void   DrawTrace(HDC hdc) const;

    Shape**   pcshape;      
    int       count;
    ShapeType currentType;
    Shape*    pdraft;
};

#endif