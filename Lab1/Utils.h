#pragma once
#include <windows.h>
 
enum DlgResult { DLG_CANCEL = 0, DLG_YES = 1, DLG_NEXT = 2, DLG_BACK = 3 };
 
enum { ID_YES = 101, ID_NEXT = 102, ID_BACK = 103, ID_LIST = 104 };
 
INT_PTR RunDialog(HINSTANCE inst, HWND parent, const wchar_t* title,
                  int cx, int cy, DLGPROC proc, LPARAM param = 0);

HWND AddControl(HWND dlg, const wchar_t* cls, const wchar_t* text, DWORD style,
                int x, int y, int w, int h, int id);
 