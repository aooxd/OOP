#ifndef FILEDIALOG_H
#define FILEDIALOG_H

#include <windows.h>
#include <string>

class FileDialog {
public:
    static bool Open(HWND owner, std::wstring& path);
    static bool Save(HWND owner, std::wstring& path);
};

#endif
