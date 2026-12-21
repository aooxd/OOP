#include "TableProcessor.h"
#include <stdexcept>

namespace {
    struct SortKey {
        bool numeric;
        double num;
        std::string text;
    };

    SortKey makeKey(const Cell& cell) {
        SortKey k;
        k.numeric = false;
        k.num = 0;
        k.text = cell.display();
        if (cell.isNumeric()) {
            try {
                k.num = cell.value();
                k.numeric = true;
            } catch (const std::exception&) {
            }
        }
        return k;
    }

    bool lessKey(const SortKey& a, const SortKey& b) {
        if (a.numeric && b.numeric) return a.num < b.num;
        if (a.numeric != b.numeric) return a.numeric;
        return a.text < b.text;
    }
}

TableProcessor::TableProcessor(Table& t) : table(t) {}

void TableProcessor::sortByColumn(int col, bool ascending, int firstRow, int lastRow) {
    if (firstRow < 0 || lastRow >= table.getRows() || firstRow > lastRow) {
        throw std::runtime_error("bad row range");
    }
    table.getCell(firstRow, col);
    for (int i = firstRow; i < lastRow; i++) {
        int best = i;
        for (int j = i + 1; j <= lastRow; j++) {
            SortKey kj = makeKey(table.getCell(j, col));
            SortKey kb = makeKey(table.getCell(best, col));
            bool better = ascending ? lessKey(kj, kb) : lessKey(kb, kj);
            if (better) best = j;
        }
        if (best != i) table.swapRows(i, best);
    }
}

std::vector<int> TableProcessor::filter(int col, const std::string& op,
                                        const std::string& value, bool hasHeader) const {
    std::vector<int> result;
    double num = 0;
    bool valueIsNum = Table::parseNumber(value, num);

    for (int r = hasHeader ? 1 : 0; r < table.getRows(); r++) {
        const Cell& cell = table.getCell(r, col);
        std::string text = cell.display();
        double cn = 0;
        bool cellIsNum = false;
        if (cell.isNumeric()) {
            try {
                cn = cell.value();
                cellIsNum = true;
            } catch (const std::exception&) {}
        }

        bool ok = false;
        if (op == "contains") {
            ok = text.find(value) != std::string::npos;
        } else if (cellIsNum && valueIsNum) {
            if (op == ">") ok = cn > num;
            else if (op == "<") ok = cn < num;
            else if (op == "=") ok = cn == num;
        } else if (op == "=") {
            ok = (text == value);
        }
        if (ok) result.push_back(r);
    }
    return result;
}

ColumnStats TableProcessor::columnStats(int col, bool hasHeader) const {
    ColumnStats s;
    s.count = 0;
    s.sum = s.average = s.min = s.max = 0;

    for (int r = hasHeader ? 1 : 0; r < table.getRows(); r++) {
        const Cell& cell = table.getCell(r, col);
        if (!cell.isNumeric()) continue;
        double v;
        try {
            v = cell.value();
        } catch (const std::exception&) {
            continue;
        }
        if (s.count == 0) { s.min = v; s.max = v; }
        if (v < s.min) s.min = v;
        if (v > s.max) s.max = v;
        s.sum += v;
        s.count++;
    }
    if (s.count > 0) s.average = s.sum / s.count;
    return s;
}
