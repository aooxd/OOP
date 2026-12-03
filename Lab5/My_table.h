#ifndef MY_TABLE_H
#define MY_TABLE_H

#include <windows.h>
#include <functional>
#include <string>
#include <vector>

struct TableRow {
    std::wstring name;
    long x1, y1, x2, y2;
};

class MyTable {
public:
    MyTable();
    ~MyTable();

    bool Open(HWND owner, HINSTANCE inst);   
    void Close();                           
    bool IsOpen() const { return hwnd_ != nullptr; }
    bool HandleMessage(MSG* msg);           

    void SetRows(const std::vector<TableRow>& rows);

    void SetOnSelect(std::function<void(int)> f) { onSelect_ = f; }  
    void SetOnDelete(std::function<void(int)> f) { onDelete_ = f; }  

private:
    MyTable(const MyTable&) = delete;
    MyTable& operator=(const MyTable&) = delete;

    static INT_PTR CALLBACK DlgProc(HWND h, UINT msg, WPARAM w, LPARAM l);
    INT_PTR Proc(UINT msg, WPARAM w, LPARAM l);
    void OnInit();
    void OnSize();
    void Fill();
    int  SelectedRow() const;
    void DeleteSelected();

    HWND hwnd_;
    HWND list_;
    HWND btnDelete_;
    bool updating_;
    std::vector<TableRow> rows_;
    std::function<void(int)> onSelect_;
    std::function<void(int)> onDelete_;
};

#endif
