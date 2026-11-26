#include "utils.h"
#include "module2.h"

namespace {

INT_PTR CALLBACK Step2Proc(HWND h, UINT msg, WPARAM w, LPARAM)
{
    switch (msg) {
    case WM_INITDIALOG:
        AddControl(h, L"STATIC", L"Крок 2 з 2. Підтвердіть дію або поверніться назад.",
                   SS_LEFT, 10, 10, 160, 28, -1);
        AddControl(h, L"BUTTON", L"< Назад", BS_PUSHBUTTON | WS_TABSTOP, 10, 50, 50, 15, ID_BACK);
        AddControl(h, L"BUTTON", L"Так", BS_DEFPUSHBUTTON | WS_TABSTOP, 65, 50, 50, 15, ID_YES);
        AddControl(h, L"BUTTON", L"Відміна", BS_PUSHBUTTON | WS_TABSTOP, 120, 50, 50, 15, IDCANCEL);
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(w)) {
        case ID_BACK:  EndDialog(h, DLG_BACK);   return TRUE;
        case ID_YES:   EndDialog(h, DLG_YES);    return TRUE;
        case IDCANCEL: EndDialog(h, DLG_CANCEL); return TRUE;
        }
        break;
    }
    return FALSE;
}

} 

int ShowStep2(HINSTANCE inst, HWND parent)
{
    return (int)RunDialog(inst, parent, L"Робота1 — крок 2", 180, 80, Step2Proc);
}