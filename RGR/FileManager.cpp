#include "FileManager.h"
#include <fstream>
#include <vector>
#include <algorithm>

namespace {
    std::string quote(const std::string& s) {
        if (s.find_first_of(",\"\n") == std::string::npos) return s;
        std::string result = "\"";
        for (size_t i = 0; i < s.size(); i++) {
            if (s[i] == '"') result += "\"\"";
            else result += s[i];
        }
        return result + "\"";
    }

    std::vector<std::string> splitLine(const std::string& line) {
        std::vector<std::string> fields;
        std::string cur;
        bool inQuotes = false;
        for (size_t i = 0; i < line.size(); i++) {
            char ch = line[i];
            if (inQuotes) {
                if (ch == '"') {
                    if (i + 1 < line.size() && line[i + 1] == '"') { cur += '"'; i++; }
                    else inQuotes = false;
                } else {
                    cur += ch;
                }
            } else if (ch == '"') {
                inQuotes = true;
            } else if (ch == ',') {
                fields.push_back(cur);
                cur.clear();
            } else if (ch != '\r') {
                cur += ch;
            }
        }
        fields.push_back(cur);
        return fields;
    }
}

bool FileManager::save(const Table& table, const std::string& filename) {
    std::ofstream out(filename);
    if (!out) return false;
    for (int r = 0; r < table.getRows(); r++) {
        for (int c = 0; c < table.getCols(); c++) {
            if (c > 0) out << ',';
            out << quote(table.getCell(r, c).raw());
        }
        out << '\n';
    }
    return true;
}

bool FileManager::load(Table& table, const std::string& filename) {
    std::ifstream in(filename);
    if (!in) return false;

    std::vector<std::vector<std::string>> data;
    std::string line;
    size_t maxCols = 0;
    while (std::getline(in, line)) {
        if (Table::trim(line).empty()) continue;
        data.push_back(splitLine(line));
        maxCols = std::max(maxCols, data.back().size());
    }
    if (data.empty()) return false;

    table.resize((int)data.size(), (int)maxCols);
    for (size_t r = 0; r < data.size(); r++) {
        for (size_t c = 0; c < data[r].size(); c++) {
            table.setCell((int)r, (int)c, data[r][c]);
        }
    }
    return true;
}
