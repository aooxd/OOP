РГР, варіант 2 - програма обробки табличних даних (C++, консоль)

Visual Studio: File > New > Project > Empty Project (C++), додати всі .h і .cpp, Ctrl+F5.

Формули: =A1+B2*3, =(A1+A2)/2, =SUM(A1:A5), =AVG(...), =MIN(...), =MAX(...), =COUNT(...)

#include-ієрархія (для пункту 5 звіту):
  main.cpp          -> Application.h
  Application.h     -> Table.h
  Application.cpp   -> Application.h, TableProcessor.h, FileManager.h
  TableProcessor.h  -> Table.h
  FileManager.h     -> Table.h
  Table.h           -> Cell.h
  Table.cpp         -> Table.h
  Cell.cpp          -> Cell.h, FormulaParser.h
  FormulaParser.cpp -> FormulaParser.h, Table.h

Класи (для пункту 6 звіту):
  Cell (абстрактний) <|-- TextCell, NumberCell, FormulaCell
  Table *-- Cell (композиція, unique_ptr)
  FormulaCell --> Table (посилання на власника)
  FormulaParser --> Table (залежність)
  TableProcessor --> Table; FileManager --> Table
  Application *-- Table; Application ..> TableProcessor, FileManager
