#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define NOMINMAX

#include <windows.h>
#include <cmath>
#include <cwchar>
#include <random>
#include <string>
#include <vector>
#include "protocol.h"
#include "grid.h"

static VectorView g_view;

static bool CopyToClipboard(HWND owner, const std::vector<double>& v) {
    std::wstring text;
    for (double x : v) {
        wchar_t buf[48];
        swprintf_s(buf, L"%.3f\r\n", x);
        text += buf;
    }

    bool opened = false;
    for (int i = 0; i < 10 && !opened; ++i) {
        opened = OpenClipboard(owner) != FALSE;
        if (!opened) Sleep(20);
    }
    if (!opened) return false;

    EmptyClipboard();
    HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, (text.size() + 1) * sizeof(wchar_t));
    if (mem) {
        wchar_t* p = static_cast<wchar_t*>(GlobalLock(mem));
        wcscpy_s(p, text.size() + 1, text.c_str());
        GlobalUnlock(mem);
        SetClipboardData(CF_UNICODETEXT, mem);       // далі пам'яттю володіє система
    }
    CloseClipboard();
    return mem != nullptr;
}

static void OnGenerate(HWND hwnd, HWND sender, GenerateParams p) {
    if (p.n < 1 || p.n > 100000) return;
    if (p.minValue > p.maxValue) std::swap(p.minValue, p.maxValue);

    std::mt19937 gen{ std::random_device{}() };
    std::uniform_real_distribution<double> dist(p.minValue, p.maxValue);
    std::vector<double> v(p.n);
    for (double& x : v)
        x = std::round(dist(gen) * 1000.0) / 1000.0;

    wchar_t title[160];
    swprintf_s(title, L"Object2: вектор із %d дробових чисел, діапазон [%g; %g]", p.n, p.minValue, p.maxValue);
    g_view.SetData(hwnd, v, title);

    CopyToClipboard(hwnd, v);
    PostMessageW(sender, MSG_OBJ2_DONE, static_cast<WPARAM>(p.n), 0);   // Object2 -> Lab6
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l) {
    switch (msg) {
    case WM_COPYDATA: {                                   // Lab6 -> Object2: параметри
        const COPYDATASTRUCT* cds = reinterpret_cast<const COPYDATASTRUCT*>(l);
        if (cds->dwData == kCmdGenerate && cds->cbData == sizeof(GenerateParams)) {
            OnGenerate(hwnd, reinterpret_cast<HWND>(w),
                       *static_cast<const GenerateParams*>(cds->lpData));
            return TRUE;
        }
        return FALSE;
    }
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
    wc.lpszClassName = kClassObj2;
    if (!RegisterClassExW(&wc)) return 0;

    HWND hwnd = CreateWindowW(kClassObj2, L"Object2 - створення вектора", WS_OVERLAPPEDWINDOW | WS_VSCROLL,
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