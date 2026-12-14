#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <cwchar>
#include <string>
#include <vector>

class VectorView {
public:
    VectorView() : top_(0) {}

    void SetData(HWND hwnd, const std::vector<double>& v, const std::wstring& title) {
        v_ = v;
        title_ = title;
        top_ = 0;
        Layout(hwnd);
        InvalidateRect(hwnd, nullptr, TRUE);
    }

    void OnSize(HWND hwnd) { Layout(hwnd); }

    void OnVScroll(HWND hwnd, WPARAM w) {
        SCROLLINFO si = { sizeof(si), SIF_ALL };
        GetScrollInfo(hwnd, SB_VERT, &si);
        int pos = si.nPos;
        switch (LOWORD(w)) {
        case SB_LINEUP:     pos -= 1; break;
        case SB_LINEDOWN:   pos += 1; break;
        case SB_PAGEUP:     pos -= static_cast<int>(si.nPage); break;
        case SB_PAGEDOWN:   pos += static_cast<int>(si.nPage); break;
        case SB_THUMBTRACK:
        case SB_THUMBPOSITION: pos = si.nTrackPos; break;
        case SB_TOP:        pos = 0; break;
        case SB_BOTTOM:     pos = si.nMax; break;
        }
        ScrollTo(hwnd, pos);
    }

    void OnWheel(HWND hwnd, WPARAM w) {
        ScrollTo(hwnd, top_ - GET_WHEEL_DELTA_WPARAM(w) / WHEEL_DELTA * 3);
    }

    void Paint(HWND hwnd) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);

        HGDIOBJ oldFont = SelectObject(hdc, GetStockObject(DEFAULT_GUI_FONT));
        SetBkMode(hdc, TRANSPARENT);
        TextOutW(hdc, kMargin, 6, title_.c_str(), static_cast<int>(title_.size()));

        const int cols = Cols(rc), vis = VisibleRows(rc);
        for (int r = 0; r < vis; ++r) {
            for (int c = 0; c < cols; ++c) {
                const size_t idx = static_cast<size_t>(top_ + r) * cols + c;
                if (idx >= v_.size()) break;
                wchar_t buf[48];
                const int len = swprintf_s(buf, L"%d: %.3f", static_cast<int>(idx) + 1, v_[idx]);
                TextOutW(hdc, kMargin + c * kCellW, kHeader + r * kCellH, buf, len);
            }
        }
        SelectObject(hdc, oldFont);
        EndPaint(hwnd, &ps);
    }

private:
    static const int kCellW = 120, kCellH = 20, kMargin = 8, kHeader = 28;

    int Cols(const RECT& rc) const        { return std::max(1, (static_cast<int>(rc.right) - 2 * kMargin) / kCellW); }
    int VisibleRows(const RECT& rc) const { return std::max(1, (static_cast<int>(rc.bottom) - kHeader - kMargin) / kCellH); }
    int TotalRows(int cols) const         { return (static_cast<int>(v_.size()) + cols - 1) / cols; }

    void Layout(HWND hwnd) {
        RECT rc;
        GetClientRect(hwnd, &rc);
        const int vis = VisibleRows(rc), total = TotalRows(Cols(rc));
        top_ = std::min(top_, std::max(0, total - vis));

        SCROLLINFO si = { sizeof(si), SIF_RANGE | SIF_PAGE | SIF_POS };
        si.nMin  = 0;
        si.nMax  = total > 0 ? total - 1 : 0;
        si.nPage = vis;
        si.nPos  = top_;
        SetScrollInfo(hwnd, SB_VERT, &si, TRUE);
    }

    void ScrollTo(HWND hwnd, int pos) {
        RECT rc;
        GetClientRect(hwnd, &rc);
        const int maxTop = std::max(0, TotalRows(Cols(rc)) - VisibleRows(rc));
        top_ = std::min(std::max(pos, 0), maxTop);
        SetScrollPos(hwnd, SB_VERT, top_, TRUE);
        InvalidateRect(hwnd, nullptr, TRUE);
    }

    std::vector<double> v_;
    std::wstring        title_;
    int                 top_;      // перший видимий рядок
};