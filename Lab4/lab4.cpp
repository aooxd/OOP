#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <commctrl.h>
#include "resource.h"
#include "my_editor.h"
#include "my_toolbar.h"

class MainWindow {
public:
    MainWindow() : hwnd_(nullptr), inst_(nullptr) {}
    bool Create(HINSTANCE inst, int nCmdShow);
    static LRESULT CALLBACK WndProcStatic(HWND hWnd, UINT msg, WPARAM w, LPARAM l);

private:
    LRESULT WndProc(UINT msg, WPARAM w, LPARAM l);
    int     OnCreate();
    bool    OnCommand(int id);
    bool    OnNotify(LPARAM lParam);
    void    OnSize();
    void    BuildMenu();
    void    SelectType(int id);

    HWND       hwnd_;
    HINSTANCE  inst_;
    MyEditor   editor_;
    MyToolbar  toolbar_;
};

LRESULT CALLBACK MainWindow::WndProcStatic(HWND hWnd, UINT msg, WPARAM w, LPARAM l) {
    MainWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto cs = reinterpret_cast<CREATESTRUCTW*>(l);
        self = static_cast<MainWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = hWnd;
    } else {
        self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));
    }
    if (self) return self->WndProc(msg, w, l);
    return DefWindowProcW(hWnd, msg, w, l);
}

LRESULT MainWindow::WndProc(UINT msg, WPARAM w, LPARAM l) {
    switch (msg) {
    case WM_CREATE:        return OnCreate();
    case WM_SIZE:          OnSize(); return 0;
    case WM_COMMAND:       if (OnCommand(LOWORD(w))) return 0; break;
    case WM_NOTIFY:        if (OnNotify(l)) return 0; break;

    case WM_LBUTTONDOWN:   editor_.OnLButtonDown(hwnd_, l); return 0;
    case WM_MOUSEMOVE:     editor_.OnMouseMove(hwnd_, l);   return 0;
    case WM_LBUTTONUP:     editor_.OnLButtonUp(hwnd_, l);   return 0;
    case WM_CAPTURECHANGED:editor_.OnCaptureChanged(hwnd_); return 0;
    case WM_PAINT:         editor_.OnPaint(hwnd_);          return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd_, msg, w, l);
}

void MainWindow::BuildMenu() {
    HMENU bar  = CreateMenu();
    HMENU file = CreatePopupMenu();
    HMENU obj  = CreatePopupMenu();
    HMENU help = CreatePopupMenu();

    AppendMenuW(file, MF_STRING, IDM_EXIT, L"Вихід");

    AppendMenuW(obj, MF_STRING, IDM_POINT,     L"Крапка");
    AppendMenuW(obj, MF_STRING, IDM_LINE,      L"Лінія");
    AppendMenuW(obj, MF_STRING, IDM_RECTANGLE, L"Прямокутник");
    AppendMenuW(obj, MF_STRING, IDM_ELLIPSE,   L"Еліпс");
    AppendMenuW(obj, MF_STRING, IDM_LINEO,     L"Лінія з кружечками");
    AppendMenuW(obj, MF_STRING, IDM_CUBE,      L"Каркас куба");

    AppendMenuW(help, MF_STRING, IDM_ABOUT, L"Про програму");

    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(file), L"Файл");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(obj),  L"Об'єкти");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(help), L"Довідка");
    SetMenu(hwnd_, bar);
}

int MainWindow::OnCreate() {
    BuildMenu();
    if (!toolbar_.Create(hwnd_, inst_)) return -1;
    SelectType(IDM_POINT);
    return 0;
}

void MainWindow::OnSize() {
    toolbar_.OnSize();
}

void MainWindow::SelectType(int id) {
    editor_.SetType(static_cast<ShapeType>(id - IDM_POINT));
    editor_.UpdateTitle(hwnd_);
    toolbar_.CheckType(id);
}

bool MainWindow::OnCommand(int id) {
    if (id >= IDM_POINT && id <= IDM_CUBE) {
        SelectType(id);
        return true;
    }
    if (id == IDM_EXIT) {
        DestroyWindow(hwnd_);
        return true;
    }
    if (id == IDM_ABOUT) {
        MessageBoxW(hwnd_, L"Лабораторна робота №4\nГрафічний редактор: множинне успадкування",
                    L"Про програму", MB_OK | MB_ICONINFORMATION);
        return true;
    }
    return false;
}

bool MainWindow::OnNotify(LPARAM lParam) {
    return toolbar_.OnNotify(lParam);
}

bool MainWindow::Create(HINSTANCE inst, int nCmdShow) {
    inst_ = inst;

    WNDCLASSEXW wcex = {};
    wcex.cbSize        = sizeof(wcex);
    wcex.style         = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc   = WndProcStatic;
    wcex.hInstance     = inst;
    wcex.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wcex.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wcex.lpszClassName = L"Lab4WindowClass";
    if (!RegisterClassExW(&wcex)) return false;

    HWND h = CreateWindowExW(0, L"Lab4WindowClass", L"Графічний редактор (Лаб 4)",
                             WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
                             CW_USEDEFAULT, CW_USEDEFAULT, 800, 600,
                             nullptr, nullptr, inst, this);
    if (!h) return false;

    ShowWindow(h, nCmdShow);
    UpdateWindow(h);
    return true;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int nCmdShow) {
    MainWindow app;
    if (!app.Create(hInstance, nCmdShow))
        return 0;

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}