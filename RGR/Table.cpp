#include "Table.h"
#include <iostream>
#include <iomanip>
#include <cstdlib>
#include <cctype>
#include <stdexcept>

Table::Table(int r, int c) : rows(0), cols(0) {
    resize(r, c);
}

void Table::resize(int r, int c) {
    if (r < 1 || c < 1) throw std::runtime_error("table size must be positive");
    cells.clear();
    rows = r;
    cols = c;
    for (int i = 0; i < rows; i++) {
        std::vector<std::unique_ptr<Cell>> line;
        for (int j = 0; j < cols; j++) {
            line.push_back(std::unique_ptr<Cell>(new TextCell("")));
        }
        cells.push_back(std::move(line));
    }
}

void Table::checkIndex(int r, int c) const {
    if (r < 0 || r >= rows || c < 0 || c >= cols) {
        throw std::runtime_error("cell is outside the table");
    }
}

std::string Table::columnName(int c) {
    std::string name;
    c++;
    while (c > 0) {
        int rem = (c - 1) % 26;
        name = char('A' + rem) + name;
        c = (c - 1) / 26;
    }
    return name;
}

bool Table::parseAddress(const std::string& s, int& r, int& c) {
    size_t i = 0;
    int col = 0;
    while (i < s.size() && std::isalpha((unsigned char)s[i])) {
        col = col * 26 + (std::toupper((unsigned char)s[i]) - 'A' + 1);
        if (col > 100000) return false;
        i++;
    }
    if (i == 0 || i == s.size() || s.size() - i > 6) return false;
    int row = 0;
    while (i < s.size()) {
        if (!std::isdigit((unsigned char)s[i])) return false;
        row = row * 10 + (s[i] - '0');
        i++;
    }
    if (row < 1) return false;
    r = row - 1;
    c = col - 1;
    return true;
}

bool Table::parseNumber(const std::string& s, double& out) {
    if (s.empty()) return false;
    for (size_t i = 0; i < s.size(); i++) {
        if (std::string("0123456789+-.eE").find(s[i]) == std::string::npos) return false;
    }
    char* end = nullptr;
    out = std::strtod(s.c_str(), &end);
    return end == s.c_str() + s.size();
}

std::string Table::trim(const std::string& s) {
    size_t a = 0, b = s.size();
    while (a < b && std::isspace((unsigned char)s[a])) a++;
    while (b > a && std::isspace((unsigned char)s[b - 1])) b--;
    return s.substr(a, b - a);
}

int Table::getRows() const { return rows; }
int Table::getCols() const { return cols; }

void Table::setCell(int r, int c, const std::string& input) {
    checkIndex(r, c);
    std::string s = trim(input);
    double number;
    if (!s.empty() && s[0] == '=') {
        cells[r][c].reset(new FormulaCell(s.substr(1), this));
    } else if (parseNumber(s, number)) {
        cells[r][c].reset(new NumberCell(number));
    } else {
        cells[r][c].reset(new TextCell(s));
    }
}

const Cell& Table::getCell(int r, int c) const {
    checkIndex(r, c);
    return *cells[r][c];
}

double Table::getNumber(int r, int c) const {
    const Cell& cell = getCell(r, c);
    if (cell.isNumeric()) return cell.value();
    if (cell.raw().empty()) return 0;
    throw std::runtime_error("cell " + columnName(c) + std::to_string(r + 1) +
                             " contains text");
}

std::vector<double> Table::getRangeNumbers(int r1, int c1, int r2, int c2) const {
    std::vector<double> result;
    for (int r = r1; r <= r2; r++) {
        for (int c = c1; c <= c2; c++) {
            const Cell& cell = getCell(r, c);
            if (cell.isNumeric()) result.push_back(cell.value());
        }
    }
    return result;
}

void Table::addRow() {
    std::vector<std::unique_ptr<Cell>> line;
    for (int j = 0; j < cols; j++) {
        line.push_back(std::unique_ptr<Cell>(new TextCell("")));
    }
    cells.push_back(std::move(line));
    rows++;
}

void Table::addColumn() {
    for (int i = 0; i < rows; i++) {
        cells[i].push_back(std::unique_ptr<Cell>(new TextCell("")));
    }
    cols++;
}

void Table::removeRow(int r) {
    checkIndex(r, 0);
    if (rows == 1) throw std::runtime_error("cannot delete the last row");
    cells.erase(cells.begin() + r);
    rows--;
}

void Table::removeColumn(int c) {
    checkIndex(0, c);
    if (cols == 1) throw std::runtime_error("cannot delete the last column");
    for (int i = 0; i < rows; i++) {
        cells[i].erase(cells[i].begin() + c);
    }
    cols--;
}

void Table::swapRows(int a, int b) {
    checkIndex(a, 0);
    checkIndex(b, 0);
    if (a == b) return;
    std::swap(cells[a], cells[b]);
    for (int c = 0; c < cols; c++) {
        cells[a][c]->moveRows(a - b);
        cells[b][c]->moveRows(b - a);
    }
}

void Table::print() const {
    std::vector<int> all;
    for (int r = 0; r < rows; r++) all.push_back(r);
    printRows(all);
}

void Table::printRows(const std::vector<int>& rowList) const {
    const int W = 12;
    std::cout << std::setw(4) << "";
    for (int c = 0; c < cols; c++) {
        std::cout << "|" << std::setw(W) << columnName(c);
    }
    std::cout << "\n" << std::string(4 + cols * (W + 1), '-') << "\n";

    for (size_t k = 0; k < rowList.size(); k++) {
        int r = rowList[k];
        std::cout << std::right << std::setw(4) << (r + 1);
        for (int c = 0; c < cols; c++) {
            const Cell& cell = getCell(r, c);
            std::string s = cell.display();
            if ((int)s.size() > W) s = s.substr(0, W - 1) + "~";
            std::cout << "|";
            if (cell.isNumeric()) std::cout << std::right << std::setw(W) << s;
            else                  std::cout << std::left << std::setw(W) << s;
        }
        std::cout << "\n";
    }
    std::cout << std::right;
}
