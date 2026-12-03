#pragma once
#include <string>
#include "Table.h"

class FileManager {
public:
    static bool save(const Table& table, const std::string& filename);
    static bool load(Table& table, const std::string& filename);
};
