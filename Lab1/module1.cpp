#include "utils.h"
#include "module1.h"

namespace {   

INT_PTR CALLBACK Step1Proc(HWND h, UINT msg, WPARAM w, LPARAM)
{
    switch (msg) {
    case WM_INITDIALOG:
        AddControl(h, L"STATIC", L"Крок 1 з 2. Натисніть «Далі >», щоб перейти до наступного вікна.",
                   SS_LEFT, 10, 10, 160, 28, -1);
        AddControl(h, L"BUTTON", L"Далі >", BS_DEFPUSHBUTTON | WS_TABSTOP, 30, 50, 55, 15, ID_NEXT);
        AddControl(h, L"BUTTON", L"Відміна", BS_PUSHBUTTON | WS_TABSTOP, 95, 50, 55, 15, IDCANCEL);
        return TRUE;

    case WM_COMMAND:
        switch (LOWORD(w)) {
        case ID_NEXT:  EndDialog(h, DLG_NEXT);   return TRUE;
        case IDCANCEL: EndDialog(h, DLG_CANCEL); return TRUE;
        }
        break;
    }
    return FALSE;
}

} 

int ShowStep1(HINSTANCE inst, HWND parent)
{
    return (int)RunDialog(inst, parent, L"Робота1 — крок 1", 180, 80, Step1Proc);
}