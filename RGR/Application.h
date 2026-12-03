#pragma once
#include <string>
#include "Table.h"

class Application {
private:
    Table table;

    void fillDemoData();
    void showMenu() const;

    std::string readLine(const std::string& prompt) const;
    int readInt(const std::string& prompt) const;
    bool askYesNo(const std::string& prompt) const;
    int readColumn() const;
    int readRowNumber() const;

    void editCell();
    void sortTable();
    void filterTable();
    void showStats();
    void saveTable();
    void loadTable();
    void newTable();
public:
    Application();
    void run();
};
