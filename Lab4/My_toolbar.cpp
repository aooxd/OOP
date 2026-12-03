#include "my_toolbar.h"
#include "resource.h"

#if defined(_MSC_VER)
#pragma comment(lib, "comctl32.lib")
#endif

namespace {
const int      kIcon  = 24;
const int      kCount = 6;
const COLORREF kMask  = RGB(255, 0, 255);   
}

MyToolbar::MyToolbar() : hwnd_(nullptr), images_(nullptr) {}

MyToolbar::~MyToolbar() {
    if (images_) ImageList_Destroy(images_);
}

HIMAGELIST MyToolbar::BuildImageList() {
    HDC screen = GetDC(nullptr);
    HDC mem    = CreateCompatibleDC(screen);
    HBITMAP bmp = CreateCompatibleBitmap(screen, kIcon * kCount, kIcon);
    ReleaseDC(nullptr, screen);
    HGDIOBJ oldBmp = SelectObject(mem, bmp);

    HBRUSH bg = CreateSolidBrush(kMask);
    RECT all = { 0, 0, kIcon * kCount, kIcon };
    FillRect(mem, &all, bg);
    DeleteObject(bg);

    HPEN   pen   = CreatePen(PS_SOLID, 2, RGB(0, 0, 0));
    HBRUSH black = CreateSolidBrush(RGB(0, 0, 0));
    HBRUSH blue  = CreateSolidBrush(RGB(135, 206, 235));
    HBRUSH gold  = CreateSolidBrush(RGB(255, 215, 0));
    HGDIOBJ oldPen   = SelectObject(mem, pen);
    HGDIOBJ oldBrush = SelectObject(mem, black);

    Ellipse(mem, 0 * kIcon + 8, 8, 0 * kIcon + 17, 17);

    SelectObject(mem, GetStockObject(NULL_BRUSH));
    MoveToEx(mem, 1 * kIcon + 4, 20, nullptr);
    LineTo(mem, 1 * kIcon + 20, 4);

    Rectangle(mem, 2 * kIcon + 4, 6, 2 * kIcon + 21, 19);

    SelectObject(mem, blue);
    Ellipse(mem, 3 * kIcon + 3, 5, 3 * kIcon + 22, 20);

    // 5-та кнопка: лінія з кружечками
    MoveToEx(mem, 4 * kIcon + 5, 19, nullptr);
    LineTo(mem, 4 * kIcon + 19, 5);
    SelectObject(mem, gold);
    Ellipse(mem, 4 * kIcon + 2,  16, 4 * kIcon + 9,  23);
    Ellipse(mem, 4 * kIcon + 15, 1,  4 * kIcon + 22, 8);

    // 6-та кнопка: каркас куба
    SelectObject(mem, GetStockObject(NULL_BRUSH));
    Rectangle(mem, 5 * kIcon + 3, 10, 5 * kIcon + 16, 22);
    Rectangle(mem, 5 * kIcon + 9, 3,  5 * kIcon + 22, 15);
    MoveToEx(mem, 5 * kIcon + 3,  10, nullptr); LineTo(mem, 5 * kIcon + 9,  3);
    MoveToEx(mem, 5 * kIcon + 16, 10, nullptr); LineTo(mem, 5 * kIcon + 22, 3);
    MoveToEx(mem, 5 * kIcon + 3,  22, nullptr); LineTo(mem, 5 * kIcon + 9,  15);
    MoveToEx(mem, 5 * kIcon + 16, 22, nullptr); LineTo(mem, 5 * kIcon + 22, 15);

    SelectObject(mem, oldBrush);
    SelectObject(mem, oldPen);
    SelectObject(mem, oldBmp);
    DeleteObject(pen);
    DeleteObject(black);
    DeleteObject(blue);
    DeleteObject(gold);
    DeleteDC(mem);

    HIMAGELIST il = ImageList_Create(kIcon, kIcon, ILC_COLOR24 | ILC_MASK, kCount, 0);
    ImageList_AddMasked(il, bmp, kMask);
    DeleteObject(bmp);
    return il;
}

bool MyToolbar::Create(HWND parent, HINSTANCE inst) {
    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_BAR_CLASSES };
    InitCommonControlsEx(&icc);

    hwnd_ = CreateWindowExW(0, TOOLBARCLASSNAMEW, nullptr,
                            WS_CHILD | WS_VISIBLE | TBSTYLE_FLAT | TBSTYLE_TOOLTIPS | CCS_TOP,
                            0, 0, 0, 0, parent,
                            reinterpret_cast<HMENU>(static_cast<INT_PTR>(IDC_TOOLBAR)),
                            inst, nullptr);
    if (!hwnd_) return false;

    SendMessageW(hwnd_, TB_BUTTONSTRUCTSIZE, sizeof(TBBUTTON), 0);

    images_ = BuildImageList();
    SendMessageW(hwnd_, TB_SETIMAGELIST, 0, reinterpret_cast<LPARAM>(images_));

    TBBUTTON b[kCount] = {};
    for (int i = 0; i < kCount; ++i) {
        b[i].iBitmap   = i;
        b[i].idCommand = IDM_POINT + i;        
        b[i].fsState   = TBSTATE_ENABLED;
        b[i].fsStyle   = TBSTYLE_CHECKGROUP;
    }
    SendMessageW(hwnd_, TB_ADDBUTTONS, kCount, reinterpret_cast<LPARAM>(b));
    SendMessageW(hwnd_, TB_AUTOSIZE, 0, 0);
    return true;
}

void MyToolbar::CheckType(int cmdId) {
    if (!hwnd_) return;
    for (int id = IDM_POINT; id <= IDM_CUBE; ++id)
        SendMessageW(hwnd_, TB_CHECKBUTTON, id, MAKELONG(id == cmdId, 0));
}

void MyToolbar::OnSize() {
    if (hwnd_) SendMessageW(hwnd_, TB_AUTOSIZE, 0, 0);
}

bool MyToolbar::OnNotify(LPARAM lParam) {
    const NMHDR* hdr = reinterpret_cast<const NMHDR*>(lParam);
    if (hdr->code != TTN_GETDISPINFOW) return false;

    NMTTDISPINFOW* tip = reinterpret_cast<NMTTDISPINFOW*>(lParam);
    switch (tip->hdr.idFrom) {
    case IDM_POINT:     tip->lpszText = const_cast<LPWSTR>(L"Крапка");       break;
    case IDM_LINE:      tip->lpszText = const_cast<LPWSTR>(L"Лінія");        break;
    case IDM_RECTANGLE: tip->lpszText = const_cast<LPWSTR>(L"Прямокутник");  break;
    case IDM_ELLIPSE:   tip->lpszText = const_cast<LPWSTR>(L"Еліпс");        break;
    case IDM_LINEO:     tip->lpszText = const_cast<LPWSTR>(L"Лінія з кружечками"); break;
    case IDM_CUBE:      tip->lpszText = const_cast<LPWSTR>(L"Каркас куба");  break;
    default: return false;
    }
    return true;
}