#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <windowsx.h>
#include <string>
#include "resource.h"
#include "MyTable.h"
#include "FileDialog.h"

class MainWindow {
public:
    MainWindow() : hwnd_(nullptr), inst_(nullptr), accel_(nullptr) {}
    ~MainWindow();
    bool Create(HINSTANCE inst, int nCmdShow, const std::wstring& startFile);
    bool TranslateAccel(MSG* msg);
    static LRESULT CALLBACK WndProcStatic(HWND hWnd, UINT msg, WPARAM w, LPARAM l);

private:
    LRESULT WndProc(UINT msg, WPARAM w, LPARAM l);
    int  OnCreate();
    void OnSize();
    void OnPaint();
    bool OnCommand(int id);
    void OnKeyDown(WPARAM key);
    void OnInitMenuPopup(HMENU menu);
    void OnLButtonDown(LPARAM l);
    void OnEndEdit(bool apply);
    void OnClose();

    void BuildMenu();
    void BuildAccelerators();
    void UpdateTitle();
    void OpenFile(const std::wstring& path);
    void DoOpen();
    bool DoSave();
    bool DoSaveAs();
    void DoUndo();
    bool ConfirmDiscard();

    HWND hwnd_;
    HINSTANCE inst_;
    HACCEL accel_;
    MyTableClass table_;
};

MainWindow::~MainWindow() {
    if (accel_) DestroyAcceleratorTable(accel_);
}

LRESULT CALLBACK MainWindow::WndProcStatic(HWND hWnd, UINT msg, WPARAM w, LPARAM l) {
    MainWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        CREATESTRUCTW* cs = reinterpret_cast<CREATESTRUCTW*>(l);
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
        case WM_ERASEBKGND:    return 1;
        case WM_PAINT:         OnPaint(); return 0;
        case WM_COMMAND:       if (OnCommand(LOWORD(w))) return 0; break;
        case WM_HSCROLL:       table_.OnHScroll(w); return 0;
        case WM_VSCROLL:       table_.OnVScroll(w); return 0;
        case WM_MOUSEWHEEL:    table_.OnMouseWheel(w); return 0;
        case WM_MOUSEHWHEEL:   table_.OnMouseHWheel(w); return 0;
        case WM_LBUTTONDOWN:   OnLButtonDown(l); return 0;
        case WM_KEYDOWN:       OnKeyDown(w); return 0;
        case WM_INITMENUPOPUP: OnInitMenuPopup(reinterpret_cast<HMENU>(w)); return 0;
        case WM_TABLE_ENDEDIT: OnEndEdit(w != 0); return 0;
        case WM_CLOSE:         OnClose(); return 0;
        case WM_DESTROY:       PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd_, msg, w, l);
}

int MainWindow::OnCreate() {
    table_.Attach(hwnd_, inst_);
    BuildMenu();
    BuildAccelerators();
    UpdateTitle();
    return 0;
}

void MainWindow::OnSize() {
    table_.OnSize();
}

void MainWindow::OnPaint() {
    table_.OnPaint(hwnd_);
}

void MainWindow::BuildMenu() {
    HMENU bar = CreateMenu();
    HMENU file = CreatePopupMenu();
    HMENU edit = CreatePopupMenu();
    HMENU help = CreatePopupMenu();

    AppendMenuW(file, MF_STRING, IDM_OPEN, L"Відкрити…\tCtrl+O");
    AppendMenuW(file, MF_STRING, IDM_SAVE, L"Записати\tCtrl+S");
    AppendMenuW(file, MF_STRING, IDM_SAVEAS, L"Записати як…");
    AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(file, MF_STRING, IDM_EXIT, L"Вихід");

    AppendMenuW(edit, MF_STRING, IDM_UNDO, L"Відміна\tCtrl+Z");

    AppendMenuW(help, MF_STRING, IDM_ABOUT, L"Про програму");

    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(file), L"Файл");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(edit), L"Редагування");
    AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(help), L"Довідка");
    SetMenu(hwnd_, bar);
}

void MainWindow::BuildAccelerators() {
    ACCEL keys[3];
    keys[0].fVirt = FCONTROL | FVIRTKEY; keys[0].key = 'O'; keys[0].cmd = IDM_OPEN;
    keys[1].fVirt = FCONTROL | FVIRTKEY; keys[1].key = 'S'; keys[1].cmd = IDM_SAVE;
    keys[2].fVirt = FCONTROL | FVIRTKEY; keys[2].key = 'Z'; keys[2].cmd = IDM_UNDO;
    accel_ = CreateAcceleratorTableW(keys, 3);
}

bool MainWindow::TranslateAccel(MSG* msg) {
    if (table_.IsEditing() || !accel_) return false;
    return TranslateAcceleratorW(hwnd_, accel_, msg) != 0;
}

void MainWindow::UpdateTitle() {
    std::wstring title = L"Таблиця";
    if (!table_.Path().empty()) title += L" - " + table_.Path();
    if (table_.IsModified()) title += L" *";
    SetWindowTextW(hwnd_, title.c_str());
}

void MainWindow::OnInitMenuPopup(HMENU menu) {
    UINT undo = table_.CanUndo() ? MF_ENABLED : MF_GRAYED;
    UINT save = table_.HasData() ? MF_ENABLED : MF_GRAYED;
    EnableMenuItem(menu, IDM_UNDO, MF_BYCOMMAND | undo);
    EnableMenuItem(menu, IDM_SAVE, MF_BYCOMMAND | save);
    EnableMenuItem(menu, IDM_SAVEAS, MF_BYCOMMAND | save);
}

void MainWindow::OnLButtonDown(LPARAM l) {
    table_.OnLButtonDown(l);
    if (!table_.IsEditing()) SetFocus(hwnd_);
    UpdateTitle();
}

void MainWindow::OnEndEdit(bool apply) {
    table_.OnEndEdit(apply);
    SetFocus(hwnd_);
    UpdateTitle();
}

void MainWindow::OnKeyDown(WPARAM key) {
    switch (key) {
        case VK_UP:    SendMessageW(hwnd_, WM_VSCROLL, SB_LINEUP, 0); break;
        case VK_DOWN:  SendMessageW(hwnd_, WM_VSCROLL, SB_LINEDOWN, 0); break;
        case VK_PRIOR: SendMessageW(hwnd_, WM_VSCROLL, SB_PAGEUP, 0); break;
        case VK_NEXT:  SendMessageW(hwnd_, WM_VSCROLL, SB_PAGEDOWN, 0); break;
        case VK_HOME:  SendMessageW(hwnd_, WM_VSCROLL, SB_TOP, 0); break;
        case VK_END:   SendMessageW(hwnd_, WM_VSCROLL, SB_BOTTOM, 0); break;
        case VK_LEFT:  SendMessageW(hwnd_, WM_HSCROLL, SB_LINELEFT, 0); break;
        case VK_RIGHT: SendMessageW(hwnd_, WM_HSCROLL, SB_LINERIGHT, 0); break;
    }
}

bool MainWindow::OnCommand(int id) {
    switch (id) {
        case IDM_OPEN:   DoOpen(); return true;
        case IDM_SAVE:   DoSave(); return true;
        case IDM_SAVEAS: DoSaveAs(); return true;
        case IDM_UNDO:   DoUndo(); return true;
        case IDM_EXIT:   SendMessageW(hwnd_, WM_CLOSE, 0, 0); return true;
        case IDM_ABOUT:
            MessageBoxW(hwnd_,
                        L"Розрахунково-графічна робота, варіант 2\nПрограма обробки табличних даних",
                        L"Про програму", MB_OK | MB_ICONINFORMATION);
            return true;
    }
    return false;
}

void MainWindow::OnClose() {
    if (ConfirmDiscard()) DestroyWindow(hwnd_);
}

bool MainWindow::ConfirmDiscard() {
    table_.EndEdit(true);
    UpdateTitle();
    if (!table_.IsModified()) return true;
    int answer = MessageBoxW(hwnd_, L"Таблицю було змінено. Записати зміни?", L"Таблиця",
                             MB_YESNOCANCEL | MB_ICONQUESTION);
    if (answer == IDCANCEL) return false;
    if (answer == IDYES) return DoSave();
    return true;
}

void MainWindow::OpenFile(const std::wstring& path) {
    if (!table_.LoadFromFile(path)) {
        MessageBoxW(hwnd_, L"Не вдалося прочитати файл.", L"Помилка", MB_OK | MB_ICONERROR);
    }
    UpdateTitle();
}

void MainWindow::DoOpen() {
    if (!ConfirmDiscard()) return;
    std::wstring path;
    if (!FileDialog::Open(hwnd_, path)) return;
    OpenFile(path);
}

bool MainWindow::DoSave() {
    table_.EndEdit(true);
    if (!table_.HasData()) return false;
    if (table_.Path().empty()) return DoSaveAs();
    if (!table_.SaveToFile(table_.Path())) {
        MessageBoxW(hwnd_, L"Не вдалося записати файл.", L"Помилка", MB_OK | MB_ICONERROR);
        return false;
    }
    UpdateTitle();
    return true;
}

bool MainWindow::DoSaveAs() {
    table_.EndEdit(true);
    if (!table_.HasData()) return false;
    std::wstring path = table_.Path();
    if (!FileDialog::Save(hwnd_, path)) return false;
    if (!table_.SaveToFile(path)) {
        MessageBoxW(hwnd_, L"Не вдалося записати файл.", L"Помилка", MB_OK | MB_ICONERROR);
        return false;
    }
    UpdateTitle();
    return true;
}

void MainWindow::DoUndo() {
    if (table_.IsEditing()) {
        table_.EndEdit(false);
    } else {
        table_.Undo();
    }
    UpdateTitle();
}

bool MainWindow::Create(HINSTANCE inst, int nCmdShow, const std::wstring& startFile) {
    inst_ = inst;
    WNDCLASSEXW wcex = {};
    wcex.cbSize = sizeof(wcex);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProcStatic;
    wcex.hInstance = inst;
    wcex.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wcex.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wcex.lpszClassName = L"MyTableWindowClass";
    if (!RegisterClassExW(&wcex)) return false;

    HWND h = CreateWindowExW(0, L"MyTableWindowClass", L"Таблиця",
                             WS_OVERLAPPEDWINDOW | WS_HSCROLL | WS_VSCROLL | WS_CLIPCHILDREN,
                             CW_USEDEFAULT, CW_USEDEFAULT, 1000, 620,
                             nullptr, nullptr, inst, this);
    if (!h) return false;
    ShowWindow(h, nCmdShow);
    UpdateWindow(h);
    if (!startFile.empty()) OpenFile(startFile);
    return true;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, LPWSTR lpCmdLine, int nCmdShow) {
    std::wstring startFile = lpCmdLine ? lpCmdLine : L"";
    while (!startFile.empty() && startFile.front() == L' ') startFile.erase(0, 1);
    while (!startFile.empty() && startFile.back() == L' ') startFile.pop_back();
    if (startFile.size() >= 2 && startFile.front() == L'"' && startFile.back() == L'"') {
        startFile = startFile.substr(1, startFile.size() - 2);
    }

    MainWindow app;
    if (!app.Create(hInstance, nCmdShow, startFile)) return 0;

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (app.TranslateAccel(&msg)) continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}
