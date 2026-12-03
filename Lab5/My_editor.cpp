#include "my_editor.h"
#include <windowsx.h>
#include <fstream>
#include <sstream>
#include <string>

MyEditor* MyEditor::instance_ = nullptr;

MyEditor& MyEditor::Instance() {
    if (!instance_)
        instance_ = new MyEditor;      
    return *instance_;
}

void MyEditor::Destroy() {
    delete instance_;                 
    instance_ = nullptr;
}

MyEditor::MyEditor() : pcshape(new Shape*[kMaxShapes]), count(0),
                       currentType(0), pdraft(nullptr), selected(-1) {
    for (int i = 0; i < kMaxShapes; ++i)
        pcshape[i] = nullptr;
}

MyEditor::~MyEditor() {
    Clear();
    delete[] pcshape;
    delete pdraft;
}

void MyEditor::Clear() {
    for (int i = 0; i < count; ++i) {
        delete pcshape[i];
        pcshape[i] = nullptr;
    }
    count = 0;
    selected = -1;
}

bool MyEditor::Remove(int i) {
    if (i < 0 || i >= count) return false;
    delete pcshape[i];
    for (int k = i; k < count - 1; ++k)
        pcshape[k] = pcshape[k + 1];
    pcshape[--count] = nullptr;
    selected = -1;
    Changed();
    return true;
}

bool MyEditor::Save(const wchar_t* path) const {
    std::ofstream f(path);
    if (!f) return false;
    for (int i = 0; i < count; ++i) {             
        const Shape* s = pcshape[i];
        f << s->Id() << ',' << s->X1() << ',' << s->Y1() << ','
          << s->X2() << ',' << s->Y2() << '\n';
    }
    return f.good();
}

bool MyEditor::Load(const wchar_t* path) {
    std::ifstream f(path);
    if (!f) return false;

    Clear();
    std::string line;
    while (count < kMaxShapes && std::getline(f, line)) {
        if (!line.empty() && line[line.size() - 1] == '\r')
            line.erase(line.size() - 1);

        std::istringstream ss(line);
        std::string id;
        long v[4];
        char sep;
        if (!std::getline(ss, id, ',')) continue;
        if (!(ss >> v[0] >> sep >> v[1] >> sep >> v[2] >> sep >> v[3])) continue;

        Shape* s = MakeShapeById(id.c_str());         
        if (!s) continue;
        s->Begin(v[0], v[1]);
        s->SetEnd(v[2], v[3]);
        pcshape[count++] = s;
    }
    Changed();
    return true;
}

void MyEditor::UpdateTitle(HWND hWnd) const {
    wchar_t buf[160];
    lstrcpyW(buf, L"Графічний редактор (Лаб 5) - Об'єкт: ");
    Shape* s = MakeShape(currentType);
    if (s) {
        lstrcatW(buf, s->Name());
        delete s;
    }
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
    pdraft = MakeShape(currentType);
    if (!pdraft) return;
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
    Changed();                            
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

    if (selected >= 0 && selected < count) {   
        HPEN pen = CreatePen(PS_SOLID, 3, RGB(255, 0, 0));
        HGDIOBJ oldPen   = SelectObject(hdc, pen);
        HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));
        pcshape[selected]->Highlight(hdc);
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(pen);
    }

    DrawTrace(hdc);
    EndPaint(hWnd, &ps);
}
