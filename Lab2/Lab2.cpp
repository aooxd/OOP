#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include "resource.h"
#include "my_editor.h"

static MyEditor g_editor;

static LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_COMMAND: {
        const int id = LOWORD(wParam);
        if (id >= IDM_POINT && id <= IDM_ELLIPSE) {        // меню "Об'єкти"
            g_editor.SetType(static_cast<ShapeType>(id - IDM_POINT));
            return 0;
        }
        if (id == IDM_EXIT) {
            DestroyWindow(hWnd);
            return 0;
        }
        if (id == IDM_ABOUT) {
            MessageBoxW(hWnd, L"Лабораторна робота №2\nГрафічний редактор об'єктів",
                        L"Про програму", MB_OK | MB_ICONINFORMATION);
            return 0;
        }
        break;
    }

    case WM_INITMENUPOPUP:
        if (!HIWORD(lParam))                               // не системне меню
            g_editor.OnInitMenuPopup(reinterpret_cast<HMENU>(wParam));
        return 0;

    case WM_LBUTTONDOWN:      g_editor.OnLButtonDown(hWnd, lParam); return 0;
    case WM_MOUSEMOVE:        g_editor.OnMouseMove(hWnd, lParam);   return 0;
    case WM_LBUTTONUP:        g_editor.OnLButtonUp(hWnd, lParam);   return 0;
    case WM_CAPTURECHANGED:   g_editor.OnCaptureChanged(hWnd);      return 0;
    case WM_PAINT:            g_editor.OnPaint(hWnd);               return 0;

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hWnd, message, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR, int nCmdShow) {
    WNDCLASSEXW wcex = {};
    wcex.cbSize        = sizeof(wcex);
    wcex.style         = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc   = WndProc;
    wcex.hInstance     = hInstance;
    wcex.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wcex.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wcex.lpszMenuName  = MAKEINTRESOURCEW(IDR_MAINMENU);
    wcex.lpszClassName = L"Lab2WindowClass";

    if (!RegisterClassExW(&wcex))
        return 0;

    HWND hWnd = CreateWindowW(L"Lab2WindowClass", L"Графічний редактор (Лаб 2)",
                              WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                              800, 600, nullptr, nullptr, hInstance, nullptr);
    if (!hWnd)
        return 0;

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}