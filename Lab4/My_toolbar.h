#ifndef MY_TOOLBAR_H
#define MY_TOOLBAR_H

#include <windows.h>
#include <commctrl.h>

class MyToolbar {
public:
    MyToolbar();
    ~MyToolbar();

    bool Create(HWND parent, HINSTANCE inst);
    void CheckType(int cmdId);     
    void OnSize();
    bool OnNotify(LPARAM lParam);     

private:
    MyToolbar(const MyToolbar&) = delete;
    MyToolbar& operator=(const MyToolbar&) = delete;

    HIMAGELIST BuildImageList();     

    HWND       hwnd_;
    HIMAGELIST images_;
};

#endif