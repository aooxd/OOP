#pragma once
#include <vector>
#include <string>
#include "Table.h"

struct ColumnStats {
    int count;
    double sum;
    double average;
    double min;
    double max;
};

class TableProcessor {
private:
    Table& table;
public:
    TableProcessor(Table& t);

    void sortByColumn(int col, bool ascending, int firstRow, int lastRow);

    std::vector<int> filter(int col, const std::string& op,
                            const std::string& value, bool hasHeader) const;

    ColumnStats columnStats(int col, bool hasHeader) const;
};
