#pragma once
#include <vector>
#include <memory>
#include <string>
#include "Cell.h"

class Table {
private:
    std::vector<std::vector<std::unique_ptr<Cell>>> cells;
    int rows;
    int cols;

    void checkIndex(int r, int c) const;
public:
    Table(int r = 5, int c = 5);
    Table(const Table&) = delete;            
    Table& operator=(const Table&) = delete;  

    static std::string columnName(int c);                        
    static bool parseAddress(const std::string& s, int& r, int& c); 
    static bool parseNumber(const std::string& s, double& out);
    static std::string trim(const std::string& s);

    int getRows() const;
    int getCols() const;

    void resize(int r, int c);  
    void setCell(int r, int c, const std::string& input);
    const Cell& getCell(int r, int c) const;
    double getNumber(int r, int c) const;
    std::vector<double> getRangeNumbers(int r1, int c1, int r2, int c2) const;

    void addRow();
    void addColumn();
    void removeRow(int r);
    void removeColumn(int c);
    void swapRows(int a, int b);

    void print() const;
    void printRows(const std::vector<int>& rowList) const;
};
