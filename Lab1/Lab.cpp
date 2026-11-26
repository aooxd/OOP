#include <windows.h>
#include <cwchar>
#include "utils.h"
#include "module1.h"
#include "module2.h"
#include "module3.h"

#define IDM_WORK1 1001
#define IDM_WORK2 1002

static HINSTANCE g_inst;
static wchar_t   g_text[256] = L"";

static void Work1(HWND hwnd)
{
    int step = 1;
    for (;;) {
        int r = (step == 1) ? ShowStep1(g_inst, hwnd) : ShowStep2(g_inst, hwnd);
        if (r == DLG_NEXT)      step = 2;
        else if (r == DLG_BACK) step = 1;
        else {
            wcscpy_s(g_text, r == DLG_YES ? L"Робота1: підтверджено (Так)" : L"Робота1: скасовано");
            break;
        }
    }
    InvalidateRect(hwnd, nullptr, TRUE);
}

static void Work2(HWND hwnd)
{
    wchar_t sel[64] = L"";
    if (ShowGroupDialog(g_inst, hwnd, sel)) {
        swprintf_s(g_text, L"Обрана група: %s", sel);
        InvalidateRect(hwnd, nullptr, TRUE);
    }
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l)
{
    switch (msg) {
    case WM_CREATE: {
        HMENU mb = CreateMenu();
        AppendMenuW(mb, MF_STRING, IDM_WORK1, L"Робота1");
        AppendMenuW(mb, MF_STRING, IDM_WORK2, L"Робота2");
        SetMenu(hwnd, mb);
        return 0;
    }
    case WM_COMMAND:
        switch (LOWORD(w)) {
        case IDM_WORK1: Work1(hwnd); return 0;
        case IDM_WORK2: Work2(hwnd); return 0;
        }
        break;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc; GetClientRect(hwnd, &rc);
        DrawTextW(dc, g_text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, w, l);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show)
{
    g_inst = inst;

    WNDCLASSEXW wc = { sizeof(wc) };          
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = inst;
    wc.hCursor       = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"Lab1Window";
    RegisterClassExW(&wc);
    HWND hwnd = CreateWindowW(L"Lab1Window", L"Lab1", WS_OVERLAPPEDWINDOW,  
                              CW_USEDEFAULT, CW_USEDEFAULT, 640, 400,
                              nullptr, nullptr, inst, nullptr);
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG m;                              
    while (GetMessageW(&m, nullptr, 0, 0)) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return (int)m.wParam;
} 

