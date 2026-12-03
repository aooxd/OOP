#include "my_editor.h"
#include <windowsx.h>

MyEditor::MyEditor() : pcshape(new Shape*[kMaxShapes]), count(0),
                       currentType(ST_POINT), pdraft(nullptr) {
    for (int i = 0; i < kMaxShapes; ++i)
        pcshape[i] = nullptr;
}

MyEditor::~MyEditor() {
    for (int i = 0; i < count; ++i)
        delete pcshape[i];
    delete[] pcshape;
    delete pdraft;
}

Shape* MyEditor::CreateShape() const {
    switch (currentType) {
    case ST_LINE:    return new LineShape;
    case ST_RECT:    return new RectShape;
    case ST_ELLIPSE: return new EllipseShape;
    case ST_LINEO:   return new LineOShape;
    case ST_CUBE:    return new CubeShape;
    default:         return new PointShape;
    }
}

void MyEditor::UpdateTitle(HWND hWnd) const {
    static const wchar_t* const names[] = { L"Крапка", L"Лінія", L"Прямокутник", L"Еліпс",
                                          L"Лінія з кружечками", L"Каркас куба" };
    wchar_t buf[160];
    lstrcpyW(buf, L"Графічний редактор (Лаб 4) - Об'єкт: ");
    lstrcatW(buf, names[currentType]);
    SetWindowTextW(hWnd, buf);
}

void MyEditor::DrawTrace(HDC hdc) const {
    if (!pdraft) return;

    const int rop = SetROP2(hdc, R2_NOTXORPEN);
    const int bk  = SetBkMode(hdc, TRANSPARENT);      
    HPEN pen = CreatePen(PS_DASH, 1, RGB(0, 0, 0));
    HGDIOBJ oldPen   = SelectObject(hdc, pen);
    HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));

    pdraft->Trace(hdc);                           

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(pen);
    SetBkMode(hdc, bk);
    SetROP2(hdc, rop);
}

void MyEditor::OnLButtonDown(HWND hWnd, LPARAM lParam) {
    if (pdraft) return;
    if (count >= kMaxShapes) {
        MessageBeep(MB_ICONEXCLAMATION);
        return;
    }
    pdraft = CreateShape();
    pdraft->Begin(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
    SetCapture(hWnd);
}

void MyEditor::OnMouseMove(HWND hWnd, LPARAM lParam) {
    if (!pdraft) return;

    HDC hdc = GetDC(hWnd);
    DrawTrace(hdc);                                  
    pdraft->SetEnd(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
    DrawTrace(hdc);                                 
    ReleaseDC(hWnd, hdc);
}

void MyEditor::OnLButtonUp(HWND hWnd, LPARAM lParam) {
    if (!pdraft) return;

    Shape* s = pdraft;
    pdraft = nullptr;
    s->SetEnd(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
    ReleaseCapture();

    pcshape[count++] = s;
    InvalidateRect(hWnd, nullptr, TRUE);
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