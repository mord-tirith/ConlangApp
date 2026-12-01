#include "SQLiteConnection.hpp"

#include <sqlite3.h>
#include <filesystem>

SQLiteConnection::~SQLiteConnection() {
    if (_db != nullptr)
        sqlite3_close_v2(_db);
}

bool    SQLiteConnection::isOpen() const {
    return _db != nullptr;
}

bool    SQLiteConnection::isDirty() const {
    return _dirty;
}