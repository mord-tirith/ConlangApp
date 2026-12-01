#include "Schema.hpp"
#include "SavefileManager.hpp"

#include <iostream>
#include <sqlite3.h>
#include <filesystem>

bool    SavefileManager::create(const std::string& path) {
    if (std::filesystem::exists(path))
        return false;

    sqlite3*    db = nullptr;

    int result = sqlite3_open(path.c_str(), &db);

    if (result != SQLITE_OK) {
        sqlite3_close(db);
        return false;
    }

    result = sqlite3_exec(
        db,
        SQL::Schema,
        nullptr,
        nullptr,
        nullptr
    );

    if (result != SQLITE_OK) {
        std::cerr << sqlite3_errmsg(db) << '\n';

        sqlite3_close(db);
        std::filesystem::remove(path);

        return false;
    }

    sqlite3_close(db);

    return true;
}
