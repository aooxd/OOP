#include "utils.h"
#include "module3.h"

namespace {   

INT_PTR CALLBACK GroupProc(HWND h, UINT msg, WPARAM w, LPARAM l)
{
    switch (msg) {
    case WM_INITDIALOG: {
        SetWindowLongPtrW(h, GWLP_USERDATA, l);         
        HWND lb = AddControl(h, L"LISTBOX", L"", WS_BORDER | WS_VSCROLL | WS_TABSTOP | LBS_NOTIFY,
                             10, 10, 160, 60, ID_LIST);
        static const wchar_t* groups[] = { L"ІМ-51", L"ІМ-52", L"ІМ-о51", L"ІМ-54", L"ІМ-43" }; 
        for (auto g : groups) SendMessageW(lb, LB_ADDSTRING, 0, (LPARAM)g);
        AddControl(h, L"BUTTON", L"Так", BS_DEFPUSHBUTTON | WS_TABSTOP, 30, 80, 55, 15, ID_YES);
        AddControl(h, L"BUTTON", L"Відміна", BS_PUSHBUTTON | WS_TABSTOP, 95, 80, 55, 15, IDCANCEL);
        return TRUE;
    }
    case WM_COMMAND:
        switch (LOWORD(w)) {
        case ID_YES: {
            HWND lb = GetDlgItem(h, ID_LIST);
            int i = (int)SendMessageW(lb, LB_GETCURSEL, 0, 0);
            if (i == LB_ERR) {
                MessageBoxW(h, L"Оберіть групу зі списку", L"Увага", MB_OK | MB_ICONWARNING);
                return TRUE;
            }
            wchar_t* out = (wchar_t*)GetWindowLongPtrW(h, GWLP_USERDATA);
            SendMessageW(lb, LB_GETTEXT, i, (LPARAM)out);
            EndDialog(h, DLG_YES);
            return TRUE;
        }
        case IDCANCEL: EndDialog(h, DLG_CANCEL); return TRUE;
        }
        break;
    }
    return FALSE;
}

} 

bool ShowGroupDialog(HINSTANCE inst, HWND parent, wchar_t out[64])
{
    return RunDialog(inst, parent, L"Робота2 — вибір групи", 180, 110, GroupProc, (LPARAM)out) == DLG_YES;
}