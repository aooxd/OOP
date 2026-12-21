РГР, варіант 2 - програма обробки табличних даних (WinAPI, C++)

Файли: main.cpp, MyTable.h/.cpp (клас MyTableClass), FileDialog.h/.cpp, resource.h
Приклад даних: mytable.txt (Delimited ASCII: стовпці розділені табуляцією, перший рядок - назви стовпців)

Компіляція (MSYS2 UCRT64 або w64devkit):
  g++ -std=c++17 -municode -mwindows -static -o MyTableApp.exe main.cpp MyTable.cpp FileDialog.cpp -lcomctl32 -lcomdlg32 -lgdi32 -luser32

Visual Studio: порожній проєкт C++, додати всі .h і .cpp, Ctrl+F5 (бібліотеки підключаються через #pragma comment).
Запуск: MyTableApp.exe  (або  MyTableApp.exe mytable.txt  - відкрити файл одразу)
