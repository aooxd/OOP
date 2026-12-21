#ifndef MYTABLE_H
#define MYTABLE_H

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>
#include <vector>

#define WM_TABLE_ENDEDIT (WM_APP + 1)

class EditCommand {
public:
    EditCommand(int row, int col, const std::wstring& oldText, const std::wstring& newText)
        : row_(row), col_(col), oldText_(oldText), newText_(newText) {}
    int Row() const { return row_; }
    int Col() const { return col_; }
    const std::wstring& OldText() const { return oldText_; }
    const std::wstring& NewText() const { return newText_; }
private:
    int row_;
    int col_;
    std::wstring oldText_;
    std::wstring newText_;
};

class MyTableClass {
public:
    MyTableClass();
    ~MyTableClass();

    void Attach(HWND parent, HINSTANCE inst);

    bool LoadFromFile(const std::wstring& path);
    bool SaveToFile(const std::wstring& path);

    void OnPaint(HWND hwnd);
    void OnSize();
    void OnHScroll(WPARAM wParam);
    void OnVScroll(WPARAM wParam);
    void OnMouseWheel(WPARAM wParam);
    void OnMouseHWheel(WPARAM wParam);
    void OnLButtonDown(LPARAM lParam);
    void OnEndEdit(bool apply);

    bool IsEditing() const { return hEdit_ != nullptr; }
    void EndEdit(bool apply);
    bool CanUndo() const { return !undo_.empty(); }
    bool Undo();
    bool HasData() const { return !headers_.empty(); }
    bool IsModified() const { return modified_; }
    const std::wstring& Path() const { return path_; }

private:
    MyTableClass(const MyTableClass&) = delete;
    MyTableClass& operator=(const MyTableClass&) = delete;

    static LRESULT CALLBACK EditSubclassProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l,
                                             UINT_PTR id, DWORD_PTR data);

    std::wstring& CellRef(int row, int col);
    int RowCount() const { return static_cast<int>(cells_.size()); }
    int ColumnAt(int contentX) const;
    RECT CellRect(int row, int col) const;
    int TextWidth(HDC dc, const std::wstring& s) const;

    void Relayout();
    void RecalcPositions();
    void WidenColumn(int col, const std::wstring& text, bool bold);
    void UpdateScrollBars();
    void SetScroll(bool horizontal, int pos);
    void Scroll(int bar, WPARAM wParam);
    void EnsureVisible(int row, int col);

    void StartEdit(int row, int col);
    void PostEndEdit(bool apply);

    void DrawCells(HDC dc, const RECT& client);
    void DrawHeaders(HDC dc, const RECT& client);

    HWND parent_;
    HINSTANCE inst_;
    HFONT font_;
    HFONT fontBold_;
    HWND hEdit_;

    std::vector<std::wstring> headers_;
    std::vector<std::vector<std::wstring>> cells_;
    int cols_;
    std::vector<int> colW_;
    std::vector<int> colX_;
    int totalW_;

    int rowH_;
    int hdrH_;
    int rowHdrW_;
    int scrollX_;
    int scrollY_;

    int selRow_;
    int selCol_;
    int editRow_;
    int editCol_;

    std::vector<EditCommand> undo_;
    std::wstring path_;
    bool modified_;
    bool utf8_;
};

#endif
