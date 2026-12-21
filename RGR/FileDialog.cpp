#include "FileDialog.h"
#include <commdlg.h>

#if defined(_MSC_VER)
#pragma comment(lib, "comdlg32.lib")
#endif

namespace {
const wchar_t kFilter[] =
    L"Текстові файли (*.txt)\0*.txt\0Усі файли (*.*)\0*.*\0";
const int kBufSize = 1024;
}

bool FileDialog::Open(HWND owner, std::wstring& path) {
    wchar_t file[kBufSize] = L"";
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = kFilter;
    ofn.lpstrFile = file;
    ofn.nMaxFile = kBufSize;
    ofn.lpstrTitle = L"Відкрити таблицю";
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_EXPLORER;
    if (!GetOpenFileNameW(&ofn)) return false;
    path = file;
    return true;
}

bool FileDialog::Save(HWND owner, std::wstring& path) {
    wchar_t file[kBufSize] = L"";
    lstrcpynW(file, path.c_str(), kBufSize);
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = kFilter;
    ofn.lpstrFile = file;
    ofn.nMaxFile = kBufSize;
    ofn.lpstrTitle = L"Записати таблицю як";
    ofn.lpstrDefExt = L"txt";
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_HIDEREADONLY | OFN_EXPLORER;
    if (!GetSaveFileNameW(&ofn)) return false;
    path = file;
    return true;
}
