#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define NOMINMAX

#include <windows.h>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <string>
#include <vector>
#include "protocol.h"

#define IDM_RUN   1001
#define IDM_EXIT  1002

enum class State { Idle, WaitObject2, WaitObject3 };     // стани менеджера

static HINSTANCE g_inst;
static HWND      g_hwnd;
static State     g_state = State::Idle;
static std::vector<std::wstring> g_log;                  // журнал обміну повідомленнями

static void Log(const std::wstring& s) {
    g_log.push_back(s);
    if (g_log.size() > 12) g_log.erase(g_log.begin());
    InvalidateRect(g_hwnd, nullptr, TRUE);
}

static const int kEditN = 201, kEditMin = 202, kEditMax = 203;

static HWND AddControl(HWND dlg, const wchar_t* cls, const wchar_t* text, DWORD style,
                       int x, int y, int w, int h, int id) {
    RECT r = { x, y, x + w, y + h };
    MapDialogRect(dlg, &r);
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style,
                             r.left, r.top, r.right - r.left, r.bottom - r.top, dlg,
                             reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g_inst, nullptr);
    SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
    return c;
}

static bool ParseDouble(const wchar_t* text, double& out) {
    wchar_t buf[64];
    wcsncpy_s(buf, text, _TRUNCATE);
    for (wchar_t* c = buf; *c; ++c)
        if (*c == L',') *c = L'.';                       // дозволяємо кому як роздільник
    wchar_t* end = nullptr;
    out = wcstod(buf, &end);
    while (end && *end == L' ') ++end;
    return end != buf && end && *end == 0;
}

static INT_PTR CALLBACK ParamsProc(HWND h, UINT msg, WPARAM w, LPARAM l) {
    switch (msg) {
    case WM_INITDIALOG:
        SetWindowLongPtrW(h, DWLP_USER, l);              // вказівник на результат
        AddControl(h, L"STATIC", L"Кількість елементів n:", SS_LEFT, 10, 12, 95, 10, -1);
        AddControl(h, L"EDIT", L"20",   WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 110, 10, 60, 12, kEditN);
        AddControl(h, L"STATIC", L"Мінімум Min:", SS_LEFT, 10, 32, 95, 10, -1);
        AddControl(h, L"EDIT", L"-100", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 110, 30, 60, 12, kEditMin);
        AddControl(h, L"STATIC", L"Максимум Max:", SS_LEFT, 10, 52, 95, 10, -1);
        AddControl(h, L"EDIT", L"100",  WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 110, 50, 60, 12, kEditMax);
        AddControl(h, L"BUTTON", L"Виконати", BS_DEFPUSHBUTTON | WS_TABSTOP, 30, 76, 55, 15, IDOK);
        AddControl(h, L"BUTTON", L"Відміна",  BS_PUSHBUTTON | WS_TABSTOP,    95, 76, 55, 15, IDCANCEL);
        return TRUE;

    case WM_COMMAND:
        if (LOWORD(w) == IDOK) {
            wchar_t a[64], b[64], c[64];
            GetDlgItemTextW(h, kEditN, a, 64);
            GetDlgItemTextW(h, kEditMin, b, 64);
            GetDlgItemTextW(h, kEditMax, c, 64);

            wchar_t* end = nullptr;
            const long n = wcstol(a, &end, 10);
            double mn = 0, mx = 0;
            const bool ok = end != a && *end == 0 && n >= 1 && n <= 100000 &&
                            ParseDouble(b, mn) && ParseDouble(c, mx) && mn <= mx;
            if (!ok) {
                MessageBoxW(h, L"Введіть n від 1 до 100000 та числа Min <= Max", L"Увага", MB_OK | MB_ICONWARNING);
                return TRUE;
            }
            GenerateParams* p = reinterpret_cast<GenerateParams*>(GetWindowLongPtrW(h, DWLP_USER));
            p->n = static_cast<int>(n);
            p->minValue = mn;
            p->maxValue = mx;
            EndDialog(h, IDOK);
            return TRUE;
        }
        if (LOWORD(w) == IDCANCEL) { EndDialog(h, IDCANCEL); return TRUE; }
        break;
    }
    return FALSE;
}

static bool ShowParamsDialog(HWND parent, GenerateParams& p) {
    alignas(DWORD) BYTE buf[512] = {};
    DLGTEMPLATE* t = reinterpret_cast<DLGTEMPLATE*>(buf);
    t->style = DS_MODALFRAME | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU;
    t->cx = 180;
    t->cy = 102;
    WORD* q = reinterpret_cast<WORD*>(t + 1);
    *q++ = 0;
    *q++ = 0;
    const wchar_t* title = L"Параметри вектора";
    memcpy(q, title, (wcslen(title) + 1) * sizeof(wchar_t));
    return DialogBoxIndirectParamW(g_inst, t, parent, ParamsProc, reinterpret_cast<LPARAM>(&p)) == IDOK;
}

static HWND EnsureProgram(const wchar_t* exe, const wchar_t* cls) {
    HWND h = FindWindowW(cls, nullptr);
    if (h) {
        Log(std::wstring(L"Знайдено запущену програму ") + exe);
        return h;
    }

    wchar_t path[MAX_PATH];
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    wchar_t* slash = wcsrchr(path, L'\\');
    if (slash) *(slash + 1) = 0;
    wcscat_s(path, exe);

    STARTUPINFOW si = { sizeof(si) };
    PROCESS_INFORMATION pi = {};
    if (!CreateProcessW(path, nullptr, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
        Log(std::wstring(L"Помилка: не вдалося запустити ") + exe);
        return nullptr;
    }
    Log(std::wstring(L"Lab6 запустила програму ") + exe);
    WaitForInputIdle(pi.hProcess, 5000);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);

    for (int i = 0; i < 100 && !h; ++i) {                // чекаємо появи вікна до 5 с
        h = FindWindowW(cls, nullptr);
        if (!h) Sleep(50);
    }
    return h;
}

static void Place(HWND h, int x, int y, int w, int hgt) {
    if (IsIconic(h)) ShowWindow(h, SW_RESTORE);
    SetWindowPos(h, nullptr, x, y, w, hgt, SWP_NOZORDER | SWP_NOACTIVATE);
}

static void Arrange(HWND h2, HWND h3) {
    RECT wa;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    const int W = wa.right - wa.left, H = wa.bottom - wa.top, top = 230;
    Place(g_hwnd, wa.left, wa.top, W, top);
    Place(h2, wa.left, wa.top + top, W / 2, H - top);
    Place(h3, wa.left + W / 2, wa.top + top, W - W / 2, H - top);
}

static void StartRun(GenerateParams p) {
    HWND h2 = EnsureProgram(L"Object2.exe", kClassObj2);
    if (!h2) return;
    HWND h3 = EnsureProgram(L"Object3.exe", kClassObj3);
    if (!h3) return;
    Arrange(h2, h3);

    COPYDATASTRUCT cds = { kCmdGenerate, sizeof(p), &p };
    g_state = State::WaitObject2;
    SetTimer(g_hwnd, 1, 5000, nullptr);                  // захист від зависання
    wchar_t s[128];
    swprintf_s(s, L"Lab6 -> Object2: WM_COPYDATA (n=%d, Min=%g, Max=%g)", p.n, p.minValue, p.maxValue);
    Log(s);
    SendMessageW(h2, WM_COPYDATA, reinterpret_cast<WPARAM>(g_hwnd), reinterpret_cast<LPARAM>(&cds));
}

static void OnObject2Done(int n) {
    if (g_state != State::WaitObject2) return;
    wchar_t s[128];
    swprintf_s(s, L"Object2 -> Lab6: готово, %d чисел у буфері обміну", n);
    Log(s);

    HWND h3 = FindWindowW(kClassObj3, nullptr);
    if (!h3) { Log(L"Помилка: Object3 не знайдено"); g_state = State::Idle; KillTimer(g_hwnd, 1); return; }
    g_state = State::WaitObject3;
    Log(L"Lab6 -> Object3: MSG_OBJ3_READ (прочитати та відсортувати)");
    PostMessageW(h3, MSG_OBJ3_READ, reinterpret_cast<WPARAM>(g_hwnd), 0);
}

static void OnObject3Done(int n) {
    if (g_state != State::WaitObject3) return;
    KillTimer(g_hwnd, 1);
    wchar_t s[128];
    swprintf_s(s, L"Object3 -> Lab6: готово, відсортовано %d чисел", n);
    Log(s);
    g_state = State::Idle;
}

static void CloseOthers() {                              // при виході закриваємо Object2 та Object3
    HWND h2 = FindWindowW(kClassObj2, nullptr);
    if (h2) PostMessageW(h2, WM_CLOSE, 0, 0);
    HWND h3 = FindWindowW(kClassObj3, nullptr);
    if (h3) PostMessageW(h3, WM_CLOSE, 0, 0);
}

static const wchar_t* StateName() {
    switch (g_state) {
    case State::WaitObject2: return L"очікування Object2";
    case State::WaitObject3: return L"очікування Object3";
    default:                 return L"вільна (Idle)";
    }
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l) {
    switch (msg) {
    case WM_CREATE: {
        HMENU bar = CreateMenu();
        HMENU work = CreatePopupMenu();
        AppendMenuW(work, MF_STRING, IDM_RUN, L"Виконати завдання...");
        AppendMenuW(work, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(work, MF_STRING, IDM_EXIT, L"Вихід");
        AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(work), L"Робота");
        SetMenu(hwnd, bar);
        return 0;
    }
    case WM_COMMAND:
        if (LOWORD(w) == IDM_RUN) {
            if (g_state != State::Idle) {
                MessageBoxW(hwnd, L"Попереднє завдання ще виконується", L"Увага", MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            GenerateParams p = { 20, -100.0, 100.0 };
            if (ShowParamsDialog(hwnd, p))
                StartRun(p);                             // далі все відбувається автоматично
            return 0;
        }
        if (LOWORD(w) == IDM_EXIT) { DestroyWindow(hwnd); return 0; }
        break;

    case MSG_OBJ2_DONE: OnObject2Done(static_cast<int>(w)); return 0;
    case MSG_OBJ3_DONE: OnObject3Done(static_cast<int>(w)); return 0;

    case WM_TIMER:
        KillTimer(hwnd, 1);
        if (g_state != State::Idle) {
            Log(L"Помилка: немає відповіді від програми, стан скинуто");
            g_state = State::Idle;
        }
        return 0;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        HGDIOBJ old = SelectObject(dc, GetStockObject(DEFAULT_GUI_FONT));
        SetBkMode(dc, TRANSPARENT);
        std::wstring head = std::wstring(L"Стан менеджера: ") + StateName();
        TextOutW(dc, 10, 8, head.c_str(), static_cast<int>(head.size()));
        int y = 30;
        for (const std::wstring& s : g_log) {
            TextOutW(dc, 10, y, s.c_str(), static_cast<int>(s.size()));
            y += 16;
        }
        SelectObject(dc, old);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_DESTROY:
        CloseOthers();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, w, l);
}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, LPWSTR, int show) {
    g_inst = inst;

    WNDCLASSEXW wc = {};
    wc.cbSize        = sizeof(wc);
    wc.style         = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = inst;
    wc.hCursor       = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = L"Lab6Window";
    if (!RegisterClassExW(&wc)) return 0;

    g_hwnd = CreateWindowW(L"Lab6Window", L"Lab6 - менеджер", WS_OVERLAPPEDWINDOW,
                           CW_USEDEFAULT, CW_USEDEFAULT, 760, 260, nullptr, nullptr, inst, nullptr);
    if (!g_hwnd) return 0;
    ShowWindow(g_hwnd, show);
    UpdateWindow(g_hwnd);

    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return static_cast<int>(m.wParam);
}