#include "Application.h"
#include "TableProcessor.h"
#include "FileManager.h"
#include <iostream>
#include <stdexcept>

Application::Application() : table(6, 4) {
    fillDemoData();
}

void Application::fillDemoData() {
    const char* data[6][4] = {
        {"Name",       "Math", "Physics",  "Sum"},
        {"Ivanov",     "90",   "75",       "=B2+C2"},
        {"Petrenko",   "65",   "80",       "=B3+C3"},
        {"Shevchenko", "88",   "92",       "=B4+C4"},
        {"Kovalenko",  "70",   "60",       "=B5+C5"},
        {"Average",    "=AVG(B2:B5)", "=AVG(C2:C5)", "=AVG(D2:D5)"}
    };
    for (int r = 0; r < 6; r++)
        for (int c = 0; c < 4; c++)
            table.setCell(r, c, data[r][c]);
}

void Application::showMenu() const {
    std::cout << "\n===== TABLE EDITOR =====\n"
              << " 1. Show table\n"
              << " 2. Edit cell (value or formula)\n"
              << " 3. Add row\n"
              << " 4. Add column\n"
              << " 5. Delete row\n"
              << " 6. Delete column\n"
              << " 7. Sort by column\n"
              << " 8. Filter rows\n"
              << " 9. Column statistics\n"
              << "10. Save to CSV file\n"
              << "11. Load from CSV file\n"
              << "12. New empty table\n"
              << " 0. Exit\n";
}

std::string Application::readLine(const std::string& prompt) const {
    std::cout << prompt;
    std::string s;
    std::getline(std::cin, s);
    return s;
}

int Application::readInt(const std::string& prompt) const {
    while (true) {
        std::string s = readLine(prompt);
        try {
            return std::stoi(s);
        } catch (const std::exception&) {
            std::cout << "Please enter an integer.\n";
            if (!std::cin) throw std::runtime_error("input closed");
        }
    }
}

bool Application::askYesNo(const std::string& prompt) const {
    std::string s = Table::trim(readLine(prompt + " (y/n): "));
    return !s.empty() && (s[0] == 'y' || s[0] == 'Y');
}

int Application::readColumn() const {
    std::string s = Table::trim(readLine("Column letter (e.g. B): "));
    int r, c;
    if (!Table::parseAddress(s + "1", r, c) || c >= table.getCols()) {
        throw std::runtime_error("no such column");
    }
    return c;
}

int Application::readRowNumber() const {
    int n = readInt("Row number: ");
    if (n < 1 || n > table.getRows()) throw std::runtime_error("no such row");
    return n - 1;
}

void Application::editCell() {
    std::string addr = Table::trim(readLine("Cell address (e.g. B3): "));
    int r, c;
    if (!Table::parseAddress(addr, r, c)) throw std::runtime_error("bad cell address");
    if (r >= table.getRows() || c >= table.getCols()) {
        throw std::runtime_error("cell is outside the table (add rows/columns first)");
    }
    std::string value = readLine("Value (number, text, or formula like =A1+B2): ");
    table.setCell(r, c, value);
}

void Application::sortTable() {
    int col = readColumn();
    bool asc = askYesNo("Ascending order?");
    int first = readInt("First row to sort: ");
    int last = readInt("Last row to sort: ");
    if (first < 1 || last > table.getRows() || first > last) {
        throw std::runtime_error("bad row range");
    }
    TableProcessor processor(table);
    processor.sortByColumn(col, asc, first - 1, last - 1);
    std::cout << "Sorted rows " << first << "-" << last
              << " (row references in moved formulas were shifted).\n";
}

void Application::filterTable() {
    int col = readColumn();
    std::string op = Table::trim(readLine("Condition (>, <, =, contains): "));
    if (op != ">" && op != "<" && op != "=" && op != "contains") {
        throw std::runtime_error("unknown condition");
    }
    std::string value = Table::trim(readLine("Value: "));
    bool header = askYesNo("Is the first row a header?");

    TableProcessor processor(table);
    std::vector<int> found = processor.filter(col, op, value, header);

    std::vector<int> toShow;
    if (header) toShow.push_back(0);
    toShow.insert(toShow.end(), found.begin(), found.end());
    table.printRows(toShow);
    std::cout << "Rows found: " << found.size() << "\n";
}

void Application::showStats() {
    int col = readColumn();
    bool header = askYesNo("Is the first row a header?");
    TableProcessor processor(table);
    ColumnStats s = processor.columnStats(col, header);
    if (s.count == 0) {
        std::cout << "No numbers in this column.\n";
        return;
    }
    std::cout << "Count: " << s.count << "\n"
              << "Sum:     " << s.sum << "\n"
              << "Average: " << s.average << "\n"
              << "Min:     " << s.min << "\n"
              << "Max:     " << s.max << "\n";
}

void Application::saveTable() {
    std::string name = Table::trim(readLine("File name (e.g. data.csv): "));
    if (FileManager::save(table, name)) std::cout << "Saved.\n";
    else std::cout << "Could not write the file.\n";
}

void Application::loadTable() {
    std::string name = Table::trim(readLine("File name (e.g. data.csv): "));
    if (FileManager::load(table, name)) std::cout << "Loaded.\n";
    else std::cout << "Could not read the file.\n";
}

void Application::newTable() {
    int r = readInt("Number of rows: ");
    int c = readInt("Number of columns: ");
    if (r < 1 || r > 100 || c < 1 || c > 26) {
        throw std::runtime_error("rows must be 1..100, columns 1..26");
    }
    table.resize(r, c);
}

void Application::run() {
    while (true) {
        showMenu();
        int choice;
        try {
            choice = readInt("Your choice: ");
        } catch (const std::exception&) {
            return;
        }
        if (choice == 0) break;

        try {
            switch (choice) {
                case 1:  table.print(); break;
                case 2:  editCell(); break;
                case 3:  table.addRow(); break;
                case 4:  table.addColumn(); break;
                case 5:  table.removeRow(readRowNumber()); break;
                case 6:  table.removeColumn(readColumn()); break;
                case 7:  sortTable(); break;
                case 8:  filterTable(); break;
                case 9:  showStats(); break;
                case 10: saveTable(); break;
                case 11: loadTable(); break;
                case 12: newTable(); break;
                default: std::cout << "Unknown menu item.\n";
            }
        } catch (const std::exception& e) {
            std::cout << "Error: " << e.what() << "\n";
        }
    }
}
