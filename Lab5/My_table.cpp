#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include "my_table.h"
#include <commctrl.h>
#include <cwchar>
#include <cstring>

#if defined(_MSC_VER)
#pragma comment(lib, "comctl32.lib")
#endif

namespace {
const int kList      = 1001;
const int kBtnDelete = 1002;
const int kButtonH   = 32;
}

MyTable::MyTable() : hwnd_(nullptr), list_(nullptr), btnDelete_(nullptr), updating_(false) {}

MyTable::~MyTable() {
    Close();
}

bool MyTable::Open(HWND owner, HINSTANCE inst) {
    if (hwnd_) return true;

    alignas(DWORD) BYTE buf[512] = {};
    DLGTEMPLATE* t = reinterpret_cast<DLGTEMPLATE*>(buf);
    t->style = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_VISIBLE;
    t->cdit  = 0;
    t->cx    = 200;
    t->cy    = 120;
    WORD* p = reinterpret_cast<WORD*>(t + 1);
    *p++ = 0;                                 
    *p++ = 0;                                
    const wchar_t* title = L"Таблиця графічних об'єктів";
    std::memcpy(p, title, (std::wcslen(title) + 1) * sizeof(wchar_t));

    HWND h = CreateDialogIndirectParamW(inst, t, owner, DlgProc, reinterpret_cast<LPARAM>(this));
    if (!h) return false;
    hwnd_ = h;

    RECT r;
    GetWindowRect(owner, &r);
    SetWindowPos(hwnd_, nullptr, r.left + 60, r.top + 90, 470, 340, SWP_NOZORDER);
    return true;
}

void MyTable::Close() {
    if (!hwnd_) return;
    HWND h = hwnd_;
    hwnd_ = nullptr;
    list_ = nullptr;
    btnDelete_ = nullptr;
    DestroyWindow(h);
}

bool MyTable::HandleMessage(MSG* msg) {
    return hwnd_ && IsDialogMessageW(hwnd_, msg);
}

void MyTable::SetRows(const std::vector<TableRow>& rows) {
    rows_ = rows;
    if (list_) Fill();
}

INT_PTR CALLBACK MyTable::DlgProc(HWND h, UINT msg, WPARAM w, LPARAM l) {
    MyTable* self = nullptr;
    if (msg == WM_INITDIALOG) {
        self = reinterpret_cast<MyTable*>(l);
        SetWindowLongPtrW(h, DWLP_USER, reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = h;
    } else {
        self = reinterpret_cast<MyTable*>(GetWindowLongPtrW(h, DWLP_USER));
    }
    return self ? self->Proc(msg, w, l) : FALSE;
}

INT_PTR MyTable::Proc(UINT msg, WPARAM w, LPARAM l) {
    switch (msg) {
    case WM_INITDIALOG:
        OnInit();
        return TRUE;

    case WM_SIZE:
        OnSize();
        return TRUE;

    case WM_COMMAND:
        if (LOWORD(w) == kBtnDelete) { DeleteSelected(); return TRUE; }
        if (LOWORD(w) == IDCANCEL)   { Close();          return TRUE; }  
        break;

    case WM_NOTIFY: {
        const NMHDR* hdr = reinterpret_cast<const NMHDR*>(l);
        if (hdr->hwndFrom != list_) break;

        if (hdr->code == LVN_ITEMCHANGED) {                  
            const NMLISTVIEW* nm = reinterpret_cast<const NMLISTVIEW*>(l);
            const bool nowSel = (nm->uNewState & LVIS_SELECTED) != 0;
            const bool wasSel = (nm->uOldState & LVIS_SELECTED) != 0;
            if (!updating_ && (nm->uChanged & LVIF_STATE) && nowSel && !wasSel && onSelect_)
                onSelect_(nm->iItem);
        } else if (hdr->code == LVN_KEYDOWN) {             
            if (reinterpret_cast<const NMLVKEYDOWN*>(l)->wVKey == VK_DELETE)
                DeleteSelected();
        }
        return TRUE;
    }

    case WM_CLOSE:
        Close();
        return TRUE;

    case WM_DESTROY:                  
        hwnd_ = nullptr;
        list_ = nullptr;
        btnDelete_ = nullptr;
        return TRUE;
    }
    return FALSE;
}

void MyTable::OnInit() {
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_LISTVIEW_CLASSES };
    InitCommonControlsEx(&icc);

    HINSTANCE inst = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hwnd_, GWLP_HINSTANCE));
    HGDIOBJ font = GetStockObject(DEFAULT_GUI_FONT);

    list_ = CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                            WS_CHILD | WS_VISIBLE | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                            0, 0, 10, 10, hwnd_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kList)), inst, nullptr);
    ListView_SetExtendedListViewStyle(list_, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    SendMessageW(list_, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);

    const wchar_t* heads[] = { L"Назва", L"x1", L"y1", L"x2", L"y2" };
    const int widths[]     = { 150, 60, 60, 60, 60 };
    for (int i = 0; i < 5; ++i) {
        LVCOLUMNW col = {};
        col.mask    = LVCF_TEXT | LVCF_WIDTH;
        col.pszText = const_cast<LPWSTR>(heads[i]);
        col.cx      = widths[i];
        ListView_InsertColumn(list_, i, &col);
    }

    btnDelete_ = CreateWindowExW(0, L"BUTTON", L"Видалити вибраний",
                                 WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
                                 0, 0, 10, 10, hwnd_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kBtnDelete)), inst, nullptr);
    SendMessageW(btnDelete_, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);

    OnSize();
    Fill();
}

void MyTable::OnSize() {
    if (!list_ || !btnDelete_) return;
    RECT rc;
    GetClientRect(hwnd_, &rc);
    MoveWindow(list_, 0, 0, rc.right, rc.bottom - kButtonH, TRUE);
    MoveWindow(btnDelete_, 8, rc.bottom - kButtonH + 4, 170, 24, TRUE);
}

void MyTable::Fill() {
    updating_ = true;                
    ListView_DeleteAllItems(list_);
    for (int i = 0; i < static_cast<int>(rows_.size()); ++i) {
        const TableRow& r = rows_[i];

        LVITEMW it = {};
        it.mask     = LVIF_TEXT;
        it.iItem    = i;
        it.pszText  = const_cast<LPWSTR>(r.name.c_str());
        ListView_InsertItem(list_, &it);

        const long v[4] = { r.x1, r.y1, r.x2, r.y2 };
        for (int c = 0; c < 4; ++c) {
            wchar_t num[32];
            swprintf_s(num, L"%ld", v[c]);
            ListView_SetItemText(list_, i, c + 1, num);
        }
    }
    updating_ = false;
}

int MyTable::SelectedRow() const {
    return list_ ? ListView_GetNextItem(list_, -1, LVNI_SELECTED) : -1;
}

void MyTable::DeleteSelected() {
    const int row = SelectedRow();
    if (row >= 0 && onDelete_)
        onDelete_(row);
}
