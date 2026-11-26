#ifndef MY_EDITOR_H
#define MY_EDITOR_H

#include <windows.h>
#include "Shape.h"

enum ShapeType { ST_POINT, ST_LINE, ST_RECT, ST_ELLIPSE };

class MyEditor {
public:
    static const int kJournalNo = 2;                  
    static const int kMaxShapes = kJournalNo + 100;   

    MyEditor();
    ~MyEditor();

    void      SetType(ShapeType t) { currentType = t; }
    ShapeType GetType() const      { return currentType; }

    void OnLButtonDown(HWND hWnd, LPARAM lParam);
    void OnMouseMove(HWND hWnd, LPARAM lParam);
    void OnLButtonUp(HWND hWnd, LPARAM lParam);
    void OnCaptureChanged(HWND hWnd);
    void OnPaint(HWND hWnd);
    void OnInitMenuPopup(HMENU hMenu);   

private:
    MyEditor(const MyEditor&) = delete;
    MyEditor& operator=(const MyEditor&) = delete;

    Shape* CreateShape() const;          
    void   DrawTrace(HDC hdc) const;     

    Shape*    pcshape[kMaxShapes];       
    int       count;
    ShapeType currentType;
    Shape*    pdraft;                    
};

#endif