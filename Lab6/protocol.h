#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

const wchar_t kClassObj2[] = L"Lab6Object2Window";
const wchar_t kClassObj3[] = L"Lab6Object3Window";

const UINT MSG_OBJ2_DONE = WM_APP + 1;   // Object2 -> Lab6:  вектор створено й записано в буфер обміну wParam = n
const UINT MSG_OBJ3_READ = WM_APP + 2;   // Lab6    -> Object3 прочитати буфер обміну та відсортувати wParam = HWND Lab6
const UINT MSG_OBJ3_DONE = WM_APP + 3;   // Object3 -> Lab6   вектор відсортовано wParam = кількість чисел

const ULONG_PTR kCmdGenerate = 1;

struct GenerateParams {
    int    n;          // кількість елементів
    double minValue;   // Min
    double maxValue;   // Max
};