#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <vector>
#include "resource.h"
#include "my_editor.h"
#include "my_toolbar.h"
#include "my_table.h"

#if defined(_MSC_VER)
#pragma comment(lib, "comdlg32.lib")
#endif

class MainWindow {
public:
    MainWindow() : hwnd_(nullptr), inst_(nullptr) {}
    bool Create(HINSTANCE inst, int nCmdShow);
    bool ProcessDialogMessage(MSG* msg) { return table_.HandleMessage(msg); }
    static LRESULT CALLBACK WndProcStatic(HWND hWnd, UINT msg, WPARAM w, LPARAM l);

private:
    MainWindow(const MainWindow&) = delete;
    MainWindow& operator=(const MainWindow&) = delete;

    LRESULT WndProc(UINT msg, WPARAM w, LPARAM l);
    int     OnCreate();
    bool    OnCommand(int id);
    bool    OnNotify(LPARAM lParam);
    void    OnSize();
    void    BuildMenu();
    void    SelectType(int id);
    void    ToggleTable();
    void    RefreshTable();
    void    SaveFile();
    void    LoadFile();
    bool    PickFile(bool save, wchar_t* path);

    HWND       hwnd_;
    HINSTANCE  inst_;
    MyToolbar  toolbar_;
    MyTable    table_;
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
    MyEditor& editor = MyEditor::Instance();       

    switch (msg) {
    case WM_CREATE:        return OnCreate();
    case WM_SIZE:          OnSize(); return 0;
    case WM_COMMAND:       if (OnCommand(LOWORD(w))) return 0; break;
    case WM_NOTIFY:        if (OnNotify(l)) return 0; break;

    case WM_INITMENUPOPUP:                       
        CheckMenuItem(reinterpret_cast<HMENU>(w), IDM_TABLE,
                      MF_BYCOMMAND | (table_.IsOpen() ? MF_CHECKED : MF_UNCHECKED));
        break;

    case WM_LBUTTONDOWN:   editor.OnLButtonDown(hwnd_, l); return 0;
    case WM_MOUSEMOVE:     editor.OnMouseMove(hwnd_, l);   return 0;
    case WM_LBUTTONUP:     editor.OnLButtonUp(hwnd_, l);   return 0;
    case WM_CAPTURECHANGED:editor.OnCaptureChanged(hwnd_); return 0;
    case WM_PAINT:         editor.OnPaint(hwnd_);          return 0;

    case WM_DESTROY:
        table_.Close();                           
        editor.SetOnChange(nullptr);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd_, msg, w, l);
}

void MainWindow::BuildMenu() {
    HMENU bar   = CreateMenu();
    HMENU file  = CreatePopupMenu();
    HMENU obj   = CreatePopupMenu();
    HMENU wnd   = CreatePopupMenu();
    HMENU help  = CreatePopupMenu();

    AppendMenuW(file, MF_STRING, IDM_OPEN, L"Відкрити...");
    AppendMenuW(file, MF_STRING, IDM_SAVE, L"Зберегти...");
    AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(file, MF_STRING, IDM_EXIT, L"Вихід");

    AppendMenuW(obj, MF_STRING, IDM_POINT,     L"Крапка");
    AppendMenuW(obj, MF_STRING, IDM_LINE,      L"Лінія");
    AppendMenuW(obj, MF_STRING, IDM_RECTANGLE, L"Прямокутник");
    AppendMenuW(obj, MF_STRING, IDM_ELLIPSE,   L"Еліпс");
    AppendMenuW(obj, MF_STRING, IDM_LINEO,     L"Лінія з кружечками");
    AppendMenuW(obj, MF_STRING, IDM_CUBE,      L"Каркас куба");

    AppendMenuW(wnd, MF_STRING, IDM_TABLE, L"Таблиця об'єктів");

    AppendMenuW(help, MF_STRING, IDM_ABOUT, L"Про програму");

    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(file), L"Файл");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(obj),  L"Об'єкти");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(wnd),  L"Вікно");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(help), L"Довідка");
    SetMenu(hwnd_, bar);
}

int MainWindow::OnCreate() {
    BuildMenu();
    if (!toolbar_.Create(hwnd_, inst_)) return -1;

    MyEditor& editor = MyEditor::Instance();
    editor.SetOnChange([this]() { RefreshTable(); });            

    table_.SetOnSelect([this](int row) {                       
        MyEditor::Instance().Select(row);
        InvalidateRect(hwnd_, nullptr, TRUE);
    });
    table_.SetOnDelete([this](int row) {                        
        MyEditor::Instance().Remove(row);
        InvalidateRect(hwnd_, nullptr, TRUE);
    });

    SelectType(IDM_POINT);
    return 0;
}

void MainWindow::OnSize() {
    toolbar_.OnSize();
}

void MainWindow::SelectType(int id) {
    MyEditor& editor = MyEditor::Instance();
    editor.SetType(id - IDM_POINT);
    editor.UpdateTitle(hwnd_);
    toolbar_.CheckType(id);
}

void MainWindow::ToggleTable() {
    if (table_.IsOpen()) {
        table_.Close();
    } else if (table_.Open(hwnd_, inst_)) {
        RefreshTable();
    }
}

void MainWindow::RefreshTable() {
    if (!table_.IsOpen()) return;
    const MyEditor& editor = MyEditor::Instance();

    std::vector<TableRow> rows;
    for (int i = 0; i < editor.Count(); ++i) {
        const Shape* s = editor.At(i);
        TableRow r = { s->Name(), s->X1(), s->Y1(), s->X2(), s->Y2() };
        rows.push_back(r);
    }
    table_.SetRows(rows);
}

bool MainWindow::PickFile(bool save, wchar_t* path) {
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner   = hwnd_;
    ofn.lpstrFilter = L"Файли CSV (*.csv)\0*.csv\0Усі файли (*.*)\0*.*\0";
    ofn.lpstrFile   = path;
    ofn.nMaxFile    = MAX_PATH;
    ofn.lpstrDefExt = L"csv";
    ofn.Flags       = save ? (OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST)
                           : (OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST);
    return (save ? GetSaveFileNameW(&ofn) : GetOpenFileNameW(&ofn)) != 0;
}

void MainWindow::SaveFile() {
    wchar_t path[MAX_PATH] = L"objects.csv";
    if (!PickFile(true, path)) return;
    if (!MyEditor::Instance().Save(path))
        MessageBoxW(hwnd_, L"Не вдалося записати файл", L"Помилка", MB_OK | MB_ICONERROR);
}

void MainWindow::LoadFile() {
    wchar_t path[MAX_PATH] = L"";
    if (!PickFile(false, path)) return;
    if (!MyEditor::Instance().Load(path))
        MessageBoxW(hwnd_, L"Не вдалося прочитати файл", L"Помилка", MB_OK | MB_ICONERROR);
    InvalidateRect(hwnd_, nullptr, TRUE);
}

bool MainWindow::OnCommand(int id) {
    if (id >= IDM_POINT && id <= IDM_CUBE) {
        SelectType(id);
        return true;
    }
    switch (id) {
    case IDM_TABLE: ToggleTable(); return true;
    case IDM_SAVE:  SaveFile();    return true;
    case IDM_OPEN:  LoadFile();    return true;
    case IDM_EXIT:
        DestroyWindow(hwnd_);
        return true;
    case IDM_ABOUT:
        MessageBoxW(hwnd_, L"Лабораторна робота №5\nБагатовіконний інтерфейс графічного редактора",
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
    wcex.lpszClassName = L"Lab5WindowClass";
    if (!RegisterClassExW(&wcex)) return false;

    HWND h = CreateWindowExW(0, L"Lab5WindowClass", L"Графічний редактор (Лаб 5)",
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
    if (!app.Create(hInstance, nCmdShow)) {
        MyEditor::Destroy();
        return 0;
    }

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (app.ProcessDialogMessage(&msg))     
            continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    MyEditor::Destroy();                       
    return static_cast<int>(msg.wParam);
}
