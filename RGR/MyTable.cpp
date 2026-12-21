#include "MyTable.h"
#include <windowsx.h>
#include <commctrl.h>
#include <algorithm>

#if defined(_MSC_VER)
#pragma comment(lib, "comctl32.lib")
#endif

namespace {

const int kNone = -2;
const int kPadX = 6;
const int kMinColW = 50;
const int kMaxColW = 320;
const int kMinEditW = 90;
const int kEditId = 501;
const COLORREF kGridColor = RGB(205, 205, 205);
const COLORREF kSelColor = RGB(0, 90, 200);

bool ReadAllBytes(const std::wstring& path, std::string& data) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size;
    if (!GetFileSizeEx(h, &size) || size.QuadPart > 200LL * 1024 * 1024) {
        CloseHandle(h);
        return false;
    }
    data.assign(static_cast<size_t>(size.QuadPart), '\0');
    size_t done = 0;
    while (done < data.size()) {
        DWORD got = 0;
        DWORD want = static_cast<DWORD>(std::min<size_t>(data.size() - done, 1 << 20));
        if (!ReadFile(h, &data[done], want, &got, nullptr) || got == 0) break;
        done += got;
    }
    CloseHandle(h);
    data.resize(done);
    return true;
}

bool WriteAllBytes(const std::wstring& path, const std::string& data) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr,
                           CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;
    size_t done = 0;
    bool ok = true;
    while (done < data.size()) {
        DWORD put = 0;
        DWORD want = static_cast<DWORD>(std::min<size_t>(data.size() - done, 1 << 20));
        if (!WriteFile(h, data.data() + done, want, &put, nullptr) || put == 0) {
            ok = false;
            break;
        }
        done += put;
    }
    CloseHandle(h);
    return ok;
}

bool DecodeText(const std::string& bytes, std::wstring& out, bool& utf8) {
    size_t offset = 0;
    if (bytes.size() >= 3 && static_cast<unsigned char>(bytes[0]) == 0xEF &&
        static_cast<unsigned char>(bytes[1]) == 0xBB &&
        static_cast<unsigned char>(bytes[2]) == 0xBF) {
        offset = 3;
    }
    const char* p = bytes.data() + offset;
    int n = static_cast<int>(bytes.size() - offset);
    out.clear();
    utf8 = true;
    if (n == 0) return true;
    int len = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, p, n, nullptr, 0);
    if (len > 0) {
        out.assign(len, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, p, n, &out[0], len);
        return true;
    }
    len = MultiByteToWideChar(CP_ACP, 0, p, n, nullptr, 0);
    if (len <= 0) return false;
    utf8 = false;
    out.assign(len, L'\0');
    MultiByteToWideChar(CP_ACP, 0, p, n, &out[0], len);
    return true;
}

bool EncodeText(const std::wstring& text, bool& utf8, std::string& out) {
    out.clear();
    if (text.empty()) return true;
    int n = static_cast<int>(text.size());
    if (!utf8) {
        BOOL usedDefault = FALSE;
        int len = WideCharToMultiByte(CP_ACP, 0, text.data(), n, nullptr, 0, nullptr, &usedDefault);
        if (len > 0 && !usedDefault) {
            out.assign(len, '\0');
            WideCharToMultiByte(CP_ACP, 0, text.data(), n, &out[0], len, nullptr, nullptr);
            return true;
        }
        utf8 = true;
    }
    int len = WideCharToMultiByte(CP_UTF8, 0, text.data(), n, nullptr, 0, nullptr, nullptr);
    if (len <= 0) return false;
    out.assign(len, '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), n, &out[0], len, nullptr, nullptr);
    return true;
}

std::vector<std::wstring> SplitLines(const std::wstring& text) {
    std::vector<std::wstring> lines;
    size_t start = 0;
    while (start <= text.size()) {
        size_t end = text.find(L'\n', start);
        if (end == std::wstring::npos) {
            if (start < text.size()) lines.push_back(text.substr(start));
            break;
        }
        size_t last = end;
        if (last > start && text[last - 1] == L'\r') last--;
        lines.push_back(text.substr(start, last - start));
        start = end + 1;
    }
    return lines;
}

std::vector<std::wstring> SplitTabs(const std::wstring& line) {
    std::vector<std::wstring> parts;
    size_t start = 0;
    while (true) {
        size_t end = line.find(L'\t', start);
        if (end == std::wstring::npos) {
            parts.push_back(line.substr(start));
            break;
        }
        parts.push_back(line.substr(start, end - start));
        start = end + 1;
    }
    return parts;
}

std::wstring Sanitize(const std::wstring& s) {
    std::wstring r = s;
    for (size_t i = 0; i < r.size(); ++i) {
        if (r[i] == L'\t' || r[i] == L'\r' || r[i] == L'\n') r[i] = L' ';
    }
    return r;
}

}

MyTableClass::MyTableClass()
    : parent_(nullptr), inst_(nullptr), font_(nullptr), fontBold_(nullptr), hEdit_(nullptr),
      cols_(0), totalW_(0), rowH_(24), hdrH_(24), rowHdrW_(40),
      scrollX_(0), scrollY_(0), selRow_(kNone), selCol_(kNone),
      editRow_(kNone), editCol_(kNone), modified_(false), utf8_(true) {}

MyTableClass::~MyTableClass() {
    if (font_) DeleteObject(font_);
    if (fontBold_) DeleteObject(fontBold_);
}

void MyTableClass::Attach(HWND parent, HINSTANCE inst) {
    parent_ = parent;
    inst_ = inst;
    font_ = CreateFontW(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                        DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    fontBold_ = CreateFontW(-16, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                            OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                            DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    HDC dc = GetDC(parent_);
    HGDIOBJ old = SelectObject(dc, font_);
    TEXTMETRICW tm;
    GetTextMetricsW(dc, &tm);
    SelectObject(dc, old);
    ReleaseDC(parent_, dc);
    rowH_ = tm.tmHeight + 8;
    hdrH_ = rowH_;
}

std::wstring& MyTableClass::CellRef(int row, int col) {
    return row < 0 ? headers_[col] : cells_[row][col];
}

int MyTableClass::TextWidth(HDC dc, const std::wstring& s) const {
    if (s.empty()) return 0;
    SIZE sz;
    GetTextExtentPoint32W(dc, s.c_str(), static_cast<int>(s.size()), &sz);
    return sz.cx;
}

void MyTableClass::RecalcPositions() {
    colX_.assign(cols_, 0);
    int x = 0;
    for (int c = 0; c < cols_; ++c) {
        colX_[c] = x;
        x += colW_[c];
    }
    totalW_ = x;
}

void MyTableClass::Relayout() {
    HDC dc = GetDC(parent_);
    colW_.assign(cols_, kMinColW);

    HGDIOBJ old = SelectObject(dc, fontBold_);
    for (int c = 0; c < cols_; ++c) {
        colW_[c] = std::max(colW_[c], TextWidth(dc, headers_[c]) + 2 * kPadX);
    }
    SelectObject(dc, font_);
    for (size_t r = 0; r < cells_.size(); ++r) {
        for (int c = 0; c < cols_; ++c) {
            colW_[c] = std::max(colW_[c], TextWidth(dc, cells_[r][c]) + 2 * kPadX);
        }
    }
    SelectObject(dc, fontBold_);
    rowHdrW_ = std::max(40, TextWidth(dc, std::to_wstring(RowCount())) + 20);
    SelectObject(dc, old);
    ReleaseDC(parent_, dc);

    for (int c = 0; c < cols_; ++c) colW_[c] = std::min(colW_[c], kMaxColW);
    RecalcPositions();
}

void MyTableClass::WidenColumn(int col, const std::wstring& text, bool bold) {
    HDC dc = GetDC(parent_);
    HGDIOBJ old = SelectObject(dc, bold ? fontBold_ : font_);
    int w = TextWidth(dc, text) + 2 * kPadX;
    SelectObject(dc, old);
    ReleaseDC(parent_, dc);
    w = std::min(w, kMaxColW);
    if (w > colW_[col]) {
        colW_[col] = w;
        RecalcPositions();
        UpdateScrollBars();
    }
}

void MyTableClass::UpdateScrollBars() {
    if (!parent_) return;
    for (int pass = 0; pass < 2; ++pass) {
        RECT rc;
        GetClientRect(parent_, &rc);
        int viewW = std::max(1, static_cast<int>(rc.right) - rowHdrW_);
        int viewH = std::max(1, static_cast<int>(rc.bottom) - hdrH_);
        int contentW = HasData() ? totalW_ : 0;
        int contentH = RowCount() * rowH_;
        scrollX_ = std::max(0, std::min(scrollX_, contentW - viewW));
        scrollY_ = std::max(0, std::min(scrollY_, contentH - viewH));

        SCROLLINFO si = {};
        si.cbSize = sizeof(si);
        si.fMask = SIF_RANGE | SIF_PAGE | SIF_POS;
        si.nMin = 0;
        si.nMax = std::max(0, contentW - 1);
        si.nPage = viewW;
        si.nPos = scrollX_;
        SetScrollInfo(parent_, SB_HORZ, &si, TRUE);

        si.nMax = std::max(0, contentH - 1);
        si.nPage = viewH;
        si.nPos = scrollY_;
        SetScrollInfo(parent_, SB_VERT, &si, TRUE);
    }
}

void MyTableClass::SetScroll(bool horizontal, int pos) {
    if (horizontal) scrollX_ = pos; else scrollY_ = pos;
    UpdateScrollBars();
    InvalidateRect(parent_, nullptr, FALSE);
}

void MyTableClass::Scroll(int bar, WPARAM wParam) {
    if (IsEditing()) EndEdit(true);
    SCROLLINFO si = {};
    si.cbSize = sizeof(si);
    si.fMask = SIF_ALL;
    GetScrollInfo(parent_, bar, &si);
    int pos = si.nPos;
    int line = (bar == SB_HORZ) ? 30 : rowH_;
    switch (LOWORD(wParam)) {
        case SB_LINEUP:        pos -= line; break;
        case SB_LINEDOWN:      pos += line; break;
        case SB_PAGEUP:        pos -= static_cast<int>(si.nPage); break;
        case SB_PAGEDOWN:      pos += static_cast<int>(si.nPage); break;
        case SB_THUMBTRACK:
        case SB_THUMBPOSITION: pos = si.nTrackPos; break;
        case SB_TOP:           pos = si.nMin; break;
        case SB_BOTTOM:        pos = si.nMax; break;
        default: return;
    }
    SetScroll(bar == SB_HORZ, pos);
}

void MyTableClass::OnHScroll(WPARAM wParam) { Scroll(SB_HORZ, wParam); }
void MyTableClass::OnVScroll(WPARAM wParam) { Scroll(SB_VERT, wParam); }

void MyTableClass::OnMouseWheel(WPARAM wParam) {
    if (IsEditing()) EndEdit(true);
    int delta = GET_WHEEL_DELTA_WPARAM(wParam);
    SetScroll(false, scrollY_ - delta * 3 * rowH_ / WHEEL_DELTA);
}

void MyTableClass::OnMouseHWheel(WPARAM wParam) {
    if (IsEditing()) EndEdit(true);
    int delta = GET_WHEEL_DELTA_WPARAM(wParam);
    SetScroll(true, scrollX_ + delta * 60 / WHEEL_DELTA);
}

void MyTableClass::OnSize() {
    if (!parent_) return;
    if (IsEditing()) EndEdit(true);
    UpdateScrollBars();
    InvalidateRect(parent_, nullptr, FALSE);
}

int MyTableClass::ColumnAt(int contentX) const {
    if (colX_.empty() || contentX < 0) return -1;
    std::vector<int>::const_iterator it = std::upper_bound(colX_.begin(), colX_.end(), contentX);
    int c = static_cast<int>(it - colX_.begin()) - 1;
    if (c < 0 || contentX >= colX_[c] + colW_[c]) return -1;
    return c;
}

RECT MyTableClass::CellRect(int row, int col) const {
    RECT r;
    r.left = rowHdrW_ + colX_[col] - scrollX_;
    r.right = r.left + colW_[col];
    if (row < 0) {
        r.top = 0;
        r.bottom = hdrH_;
    } else {
        r.top = hdrH_ + row * rowH_ - scrollY_;
        r.bottom = r.top + rowH_;
    }
    return r;
}

void MyTableClass::EnsureVisible(int row, int col) {
    RECT rc;
    GetClientRect(parent_, &rc);
    int viewW = std::max(1, static_cast<int>(rc.right) - rowHdrW_);
    int viewH = std::max(1, static_cast<int>(rc.bottom) - hdrH_);

    int left = colX_[col];
    int right = left + colW_[col];
    if (left < scrollX_ || colW_[col] > viewW) scrollX_ = left;
    else if (right > scrollX_ + viewW) scrollX_ = right - viewW;

    if (row >= 0) {
        int top = row * rowH_;
        int bottom = top + rowH_;
        if (top < scrollY_) scrollY_ = top;
        else if (bottom > scrollY_ + viewH) scrollY_ = bottom - viewH;
    }
    UpdateScrollBars();
}

void MyTableClass::OnLButtonDown(LPARAM lParam) {
    int x = GET_X_LPARAM(lParam);
    int y = GET_Y_LPARAM(lParam);
    if (IsEditing()) EndEdit(true);
    if (!HasData() || x < rowHdrW_) return;

    int col = ColumnAt(x - rowHdrW_ + scrollX_);
    if (col < 0) return;

    int row;
    if (y < hdrH_) {
        row = -1;
    } else {
        row = (y - hdrH_ + scrollY_) / rowH_;
        if (row >= RowCount()) return;
    }
    StartEdit(row, col);
}

void MyTableClass::StartEdit(int row, int col) {
    EnsureVisible(row, col);
    RECT cr = CellRect(row, col);
    int w = std::max(static_cast<int>(cr.right - cr.left), kMinEditW);
    editRow_ = row;
    editCol_ = col;
    selRow_ = row;
    selCol_ = col;
    hEdit_ = CreateWindowExW(0, L"EDIT", CellRef(row, col).c_str(),
                             WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL | ES_LEFT,
                             cr.left, cr.top, w, cr.bottom - cr.top,
                             parent_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kEditId)),
                             inst_, nullptr);
    if (!hEdit_) return;
    SendMessageW(hEdit_, WM_SETFONT, reinterpret_cast<WPARAM>(font_), TRUE);
    SetWindowSubclass(hEdit_, EditSubclassProc, 1, reinterpret_cast<DWORD_PTR>(this));
    SendMessageW(hEdit_, EM_SETSEL, 0, -1);
    SetFocus(hEdit_);
    InvalidateRect(parent_, nullptr, FALSE);
}

void MyTableClass::PostEndEdit(bool apply) {
    PostMessageW(parent_, WM_TABLE_ENDEDIT, apply ? 1 : 0, 0);
}

LRESULT CALLBACK MyTableClass::EditSubclassProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l,
                                                UINT_PTR id, DWORD_PTR data) {
    MyTableClass* self = reinterpret_cast<MyTableClass*>(data);
    switch (msg) {
        case WM_GETDLGCODE:
            return DLGC_WANTALLKEYS | DLGC_WANTCHARS;
        case WM_KEYDOWN:
            if (w == VK_RETURN) { self->PostEndEdit(true); return 0; }
            if (w == VK_ESCAPE) { self->PostEndEdit(false); return 0; }
            break;
        case WM_CHAR:
            if (w == VK_RETURN || w == VK_ESCAPE) return 0;
            break;
        case WM_KILLFOCUS:
            if (self->IsEditing()) self->PostEndEdit(true);
            break;
        case WM_NCDESTROY:
            RemoveWindowSubclass(hwnd, EditSubclassProc, id);
            break;
    }
    return DefSubclassProc(hwnd, msg, w, l);
}

void MyTableClass::OnEndEdit(bool apply) {
    EndEdit(apply);
}

void MyTableClass::EndEdit(bool apply) {
    if (!hEdit_) return;
    HWND h = hEdit_;
    hEdit_ = nullptr;
    int len = GetWindowTextLengthW(h);
    std::wstring text(static_cast<size_t>(len) + 1, L'\0');
    GetWindowTextW(h, &text[0], len + 1);
    text.resize(len);
    DestroyWindow(h);

    if (apply) {
        text = Sanitize(text);
        std::wstring& cell = CellRef(editRow_, editCol_);
        if (cell != text) {
            undo_.push_back(EditCommand(editRow_, editCol_, cell, text));
            cell = text;
            modified_ = true;
            WidenColumn(editCol_, text, editRow_ < 0);
        }
    }
    InvalidateRect(parent_, nullptr, FALSE);
}

bool MyTableClass::Undo() {
    if (undo_.empty()) return false;
    EndEdit(false);
    EditCommand cmd = undo_.back();
    undo_.pop_back();
    CellRef(cmd.Row(), cmd.Col()) = cmd.OldText();
    modified_ = true;
    selRow_ = cmd.Row();
    selCol_ = cmd.Col();
    EnsureVisible(cmd.Row(), cmd.Col());
    InvalidateRect(parent_, nullptr, FALSE);
    return true;
}

bool MyTableClass::LoadFromFile(const std::wstring& path) {
    std::string bytes;
    if (!ReadAllBytes(path, bytes)) return false;
    std::wstring text;
    bool utf8 = true;
    if (!DecodeText(bytes, text, utf8)) return false;
    std::vector<std::wstring> lines = SplitLines(text);
    if (lines.empty()) return false;

    EndEdit(false);
    std::vector<std::wstring> headers = SplitTabs(lines[0]);
    std::vector<std::vector<std::wstring>> rows;
    size_t cols = headers.size();
    for (size_t i = 1; i < lines.size(); ++i) {
        rows.push_back(SplitTabs(lines[i]));
        cols = std::max(cols, rows.back().size());
    }
    headers.resize(cols);
    for (size_t i = 0; i < rows.size(); ++i) rows[i].resize(cols);

    headers_.swap(headers);
    cells_.swap(rows);
    cols_ = static_cast<int>(cols);
    undo_.clear();
    path_ = path;
    modified_ = false;
    utf8_ = utf8;
    scrollX_ = 0;
    scrollY_ = 0;
    selRow_ = kNone;
    selCol_ = kNone;

    Relayout();
    UpdateScrollBars();
    InvalidateRect(parent_, nullptr, TRUE);
    return true;
}

bool MyTableClass::SaveToFile(const std::wstring& path) {
    EndEdit(true);
    std::wstring text;
    std::vector<const std::vector<std::wstring>*> all;
    all.push_back(&headers_);
    for (size_t r = 0; r < cells_.size(); ++r) all.push_back(&cells_[r]);
    for (size_t i = 0; i < all.size(); ++i) {
        for (int c = 0; c < cols_; ++c) {
            if (c > 0) text += L'\t';
            text += (*all[i])[c];
        }
        text += L"\r\n";
    }
    std::string bytes;
    if (!EncodeText(text, utf8_, bytes)) return false;
    if (!WriteAllBytes(path, bytes)) return false;
    path_ = path;
    modified_ = false;
    return true;
}

void MyTableClass::DrawCells(HDC dc, const RECT& client) {
    int saved = SaveDC(dc);
    IntersectClipRect(dc, rowHdrW_, hdrH_, client.right, client.bottom);
    SelectObject(dc, font_);
    SetTextColor(dc, RGB(0, 0, 0));
    HPEN grid = CreatePen(PS_SOLID, 1, kGridColor);
    SelectObject(dc, grid);

    int viewW = client.right - rowHdrW_;
    int viewH = client.bottom - hdrH_;
    int r0 = scrollY_ / rowH_;
    int r1 = std::min(RowCount() - 1, (scrollY_ + viewH) / rowH_);
    int c0 = std::max(0, ColumnAt(scrollX_));
    int c1 = ColumnAt(std::min(scrollX_ + viewW, totalW_ - 1));
    if (c1 < 0) c1 = cols_ - 1;

    for (int r = r0; r <= r1; ++r) {
        for (int c = c0; c <= c1; ++c) {
            RECT cr = CellRect(r, c);
            MoveToEx(dc, cr.right - 1, cr.top, nullptr);
            LineTo(dc, cr.right - 1, cr.bottom - 1);
            LineTo(dc, cr.left - 1, cr.bottom - 1);
            RECT tr = cr;
            tr.left += kPadX;
            tr.right -= kPadX;
            const std::wstring& s = cells_[r][c];
            DrawTextW(dc, s.c_str(), static_cast<int>(s.size()), &tr,
                      DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_NOPREFIX | DT_END_ELLIPSIS);
        }
    }

    if (selRow_ >= 0 && selCol_ >= 0 && selRow_ < RowCount() && selCol_ < cols_) {
        RECT cr = CellRect(selRow_, selCol_);
        HBRUSH sel = CreateSolidBrush(kSelColor);
        FrameRect(dc, &cr, sel);
        InflateRect(&cr, -1, -1);
        FrameRect(dc, &cr, sel);
        DeleteObject(sel);
    }
    DeleteObject(grid);
    RestoreDC(dc, saved);
}

void MyTableClass::DrawHeaders(HDC dc, const RECT& client) {
    int saved = SaveDC(dc);
    HBRUSH face = GetSysColorBrush(COLOR_BTNFACE);
    SetTextColor(dc, RGB(0, 0, 0));
    SelectObject(dc, fontBold_);

    int viewW = client.right - rowHdrW_;
    int viewH = client.bottom - hdrH_;
    int c0 = std::max(0, ColumnAt(scrollX_));
    int c1 = ColumnAt(std::min(scrollX_ + viewW, totalW_ - 1));
    if (c1 < 0) c1 = cols_ - 1;

    SaveDC(dc);
    IntersectClipRect(dc, rowHdrW_, 0, client.right, hdrH_);
    for (int c = c0; c <= c1; ++c) {
        RECT hr = CellRect(-1, c);
        FillRect(dc, &hr, face);
        DrawEdge(dc, &hr, BDR_RAISEDINNER, BF_RECT);
        RECT tr = hr;
        tr.left += kPadX;
        tr.right -= kPadX;
        DrawTextW(dc, headers_[c].c_str(), static_cast<int>(headers_[c].size()), &tr,
                  DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_NOPREFIX | DT_END_ELLIPSIS);
    }
    RestoreDC(dc, -1);

    SaveDC(dc);
    IntersectClipRect(dc, 0, hdrH_, rowHdrW_, client.bottom);
    int r0 = scrollY_ / rowH_;
    int r1 = std::min(RowCount() - 1, (scrollY_ + viewH) / rowH_);
    for (int r = r0; r <= r1; ++r) {
        RECT hr;
        hr.left = 0;
        hr.right = rowHdrW_;
        hr.top = hdrH_ + r * rowH_ - scrollY_;
        hr.bottom = hr.top + rowH_;
        FillRect(dc, &hr, face);
        DrawEdge(dc, &hr, BDR_RAISEDINNER, BF_RECT);
        std::wstring n = std::to_wstring(r + 1);
        DrawTextW(dc, n.c_str(), static_cast<int>(n.size()), &hr,
                  DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_NOPREFIX);
    }
    RestoreDC(dc, -1);

    RECT corner = { 0, 0, rowHdrW_, hdrH_ };
    FillRect(dc, &corner, face);
    DrawEdge(dc, &corner, BDR_RAISEDINNER, BF_RECT);
    RestoreDC(dc, saved);
}

void MyTableClass::OnPaint(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT rc;
    GetClientRect(hwnd, &rc);
    if (rc.right > 0 && rc.bottom > 0) {
        HDC mem = CreateCompatibleDC(hdc);
        HBITMAP bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
        HGDIOBJ oldBmp = SelectObject(mem, bmp);
        FillRect(mem, &rc, static_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
        SetBkMode(mem, TRANSPARENT);

        if (HasData()) {
            DrawCells(mem, rc);
            DrawHeaders(mem, rc);
        } else {
            SelectObject(mem, font_);
            SetTextColor(mem, RGB(110, 110, 110));
            DrawTextW(mem, L"Виберіть пункт меню «Файл – Відкрити…», щоб завантажити таблицю",
                      -1, &rc, DT_SINGLELINE | DT_VCENTER | DT_CENTER | DT_NOPREFIX);
        }
        BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, oldBmp);
        DeleteObject(bmp);
        DeleteDC(mem);
    }
    EndPaint(hwnd, &ps);
}
