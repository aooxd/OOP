#include "my_editor.h"
#include "resource.h"
#include <windowsx.h>     

MyEditor::MyEditor() : count(0), currentType(ST_POINT), pdraft(nullptr) {
    for (int i = 0; i < kMaxShapes; ++i)
        pcshape[i] = nullptr;
}

MyEditor::~MyEditor() {
    for (int i = 0; i < count; ++i)
        delete pcshape[i];
    delete pdraft;
}

Shape* MyEditor::CreateShape() const {
    switch (currentType) {
    case ST_LINE:    return new LineShape;
    case ST_RECT:    return new RectShape;
    case ST_ELLIPSE: return new EllipseShape;
    default:         return new PointShape;
    }
}

void MyEditor::DrawTrace(HDC hdc) const {
    if (!pdraft) return;

    const int rop = SetROP2(hdc, R2_NOTXORPEN);
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(0, 0, 255));
    HGDIOBJ oldPen   = SelectObject(hdc, pen);
    HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));

    pdraft->Trace(hdc);                    // поліморфний виклик

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(pen);
    SetROP2(hdc, rop);
}

void MyEditor::OnLButtonDown(HWND hWnd, LPARAM lParam) {
    if (pdraft) return;
    if (count >= kMaxShapes) {             // масив заповнено
        MessageBeep(MB_ICONEXCLAMATION);
        return;
    }
    pdraft = CreateShape();
    pdraft->Begin(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
    SetCapture(hWnd);                      // отримувати миш, навіть вийшовши за вікно
}

void MyEditor::OnMouseMove(HWND hWnd, LPARAM lParam) {
    if (!pdraft) return;

    HDC hdc = GetDC(hWnd);
    DrawTrace(hdc);                        // стерти старий слід
    pdraft->SetEnd(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
    DrawTrace(hdc);                        // намалювати новий
    ReleaseDC(hWnd, hdc);
}

void MyEditor::OnLButtonUp(HWND hWnd, LPARAM lParam) {
    if (!pdraft) return;

    Shape* s = pdraft;
    pdraft = nullptr;                      // до ReleaseCapture, щоб OnCaptureChanged нічого не видаляв
    s->SetEnd(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
    ReleaseCapture();

    pcshape[count++] = s;
    InvalidateRect(hWnd, nullptr, TRUE);   // перемалювання прибирає слід
}

void MyEditor::OnCaptureChanged(HWND hWnd) {
    if (!pdraft) return;
    delete pdraft;
    pdraft = nullptr;
    InvalidateRect(hWnd, nullptr, TRUE);
}

void MyEditor::OnPaint(HWND hWnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hWnd, &ps);

    for (int i = 0; i < count; ++i)
        pcshape[i]->Show(hdc);             

    DrawTrace(hdc);                        
    EndPaint(hWnd, &ps);
}

void MyEditor::OnInitMenuPopup(HMENU hMenu) {
    for (int id = IDM_POINT; id <= IDM_ELLIPSE; ++id) {
        const bool current = (id - IDM_POINT) == static_cast<int>(currentType);
        CheckMenuItem(hMenu, id, MF_BYCOMMAND | (current ? MF_CHECKED : MF_UNCHECKED));
    }
}