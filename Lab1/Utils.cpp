#include "utils.h"
#include <cwchar>
#include <cstring>

INT_PTR RunDialog(HINSTANCE inst, HWND parent, const wchar_t* title,
                  int cx, int cy, DLGPROC proc, LPARAM param)
{
    alignas(DWORD) BYTE buf[512] = {};
    DLGTEMPLATE* t = reinterpret_cast<DLGTEMPLATE*>(buf);
    t->style = DS_MODALFRAME | DS_CENTER | WS_POPUP | WS_CAPTION | WS_SYSMENU;
    t->cdit = 0;                    
    t->cx = (short)cx;
    t->cy = (short)cy;

    WORD* p = reinterpret_cast<WORD*>(t + 1);
    *p++ = 0;                       
    *p++ = 0;                    
    std::memcpy(p, title, (std::wcslen(title) + 1) * sizeof(wchar_t)); 

    return DialogBoxIndirectParamW(inst, t, parent, proc, param);
}

HWND AddControl(HWND dlg, const wchar_t* cls, const wchar_t* text, DWORD style,
                int x, int y, int w, int h, int id)
{
    RECT r = { x, y, x + w, y + h };
    MapDialogRect(dlg, &r);           
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style,
        r.left, r.top, r.right - r.left, r.bottom - r.top, dlg,
        (HMENU)(INT_PTR)id, (HINSTANCE)GetWindowLongPtrW(dlg, GWLP_HINSTANCE), nullptr);
    SendMessageW(c, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), TRUE);
    return c;
}