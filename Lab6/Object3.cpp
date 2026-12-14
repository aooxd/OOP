#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define NOMINMAX

#include <windows.h>
#include <algorithm>
#include <cstdlib>
#include <cwchar>
#include <string>
#include <vector>
#include "protocol.h"
#include "grid.h"

static VectorView g_view;

static bool ReadClipboard(HWND owner, std::vector<double>& out) {
    bool opened = false;
    for (int i = 0; i < 10 && !opened; ++i) {
        opened = OpenClipboard(owner) != FALSE;
        if (!opened) Sleep(20);
    }
    if (!opened) return false;

    HANDLE h = GetClipboardData(CF_UNICODETEXT);
    if (h) {
        const wchar_t* text = static_cast<const wchar_t*>(GlobalLock(h));
        if (text) {
            const wchar_t* s = text;
            while (*s) {
                wchar_t* end = nullptr;
                const double x = wcstod(s, &end);
                if (end == s) { ++s; continue; }        // не число: пропускаємо символ
                out.push_back(x);
                s = end;
            }
            GlobalUnlock(h);
        }
    }
    CloseClipboard();
    return !out.empty();
}

static void OnRead(HWND hwnd, HWND sender) {
    std::vector<double> v;
    ReadClipboard(hwnd, v);
    std::sort(v.begin(), v.end());                       // сортування за зростанням

    wchar_t title[160];
    swprintf_s(title, L"Object3: відсортований вектор (%d чисел, за зростанням)", static_cast<int>(v.size()));
    g_view.SetData(hwnd, v, title);

    PostMessageW(sender, MSG_OBJ3_DONE, static_cast<WPARAM>(v.size()), 0);   // Object3 -> Lab6
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l) {
    switch (msg) {
    case MSG_OBJ3_READ:                                   // Lab6 -> Object3
        OnRead(hwnd, reinterpret_cast<HWND>(w));
        return 0;
    case WM_SIZE:       g_view.OnSize(hwnd);        return 0;
    case WM_VSCROLL:    g_view.OnVScroll(hwnd, w);  return 0;
    case WM_MOUSEWHEEL: g_view.OnWheel(hwnd, w);    return 0;
    case WM_PAINT:      g_view.Paint(hwnd);         return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, w, l);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, LPWSTR, int show) {
    WNDCLASSEXW wc = {};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = inst;
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = kClassObj3;
    if (!RegisterClassExW(&wc)) return 0;

    HWND hwnd = CreateWindowW(kClassObj3, L"Object3 - сортування", WS_OVERLAPPEDWINDOW | WS_VSCROLL,
                              CW_USEDEFAULT, CW_USEDEFAULT, 520, 480, nullptr, nullptr, inst, nullptr);
    if (!hwnd) return 0;
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return static_cast<int>(m.wParam);
}