#ifndef MY_EDITOR_H
#define MY_EDITOR_H

#include <windows.h>
#include <functional>
#include "Shape.h"

class MyEditor {
public:
    static constexpr int kJournalNo = 3;
    static constexpr int kMaxShapes = kJournalNo + 100;

    static MyEditor& Instance();
    static void      Destroy();

    void SetType(int t)   { currentType = t; }
    int  GetType() const  { return currentType; }
    void UpdateTitle(HWND hWnd) const;

    int          Count() const   { return count; }
    const Shape* At(int i) const { return pcshape[i]; }
    bool         Remove(int i);                
    void         Select(int i)   { selected = i; }  
    bool         Save(const wchar_t* path) const;    
    bool         Load(const wchar_t* path);         

    void SetOnChange(std::function<void()> f) { onChange = f; }

    void OnLButtonDown(HWND hWnd, LPARAM lParam);
    void OnMouseMove(HWND hWnd, LPARAM lParam);
    void OnLButtonUp(HWND hWnd, LPARAM lParam);
    void OnCaptureChanged(HWND hWnd);
    void OnPaint(HWND hWnd);

private:
    MyEditor();
    ~MyEditor();
    MyEditor(const MyEditor&) = delete;
    MyEditor& operator=(const MyEditor&) = delete;

    void DrawTrace(HDC hdc) const;
    void Clear();
    void Changed() { if (onChange) onChange(); }

    static MyEditor* instance_;

    Shape**   pcshape;     
    int       count;
    int       currentType;
    Shape*    pdraft;
    int       selected;
    std::function<void()> onChange;
};

#endif
