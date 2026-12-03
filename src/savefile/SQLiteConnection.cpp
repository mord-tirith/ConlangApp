#include "Schema.hpp"
#include "SQLiteConnection.hpp"

#include <sqlite3.h>
#include <filesystem>

namespace {
    constexpr int   APPLICATION_ID = 0x434f4E4C;
}

SQLiteConnection::~SQLiteConnection() {
    if (_db != nullptr)
        sqlite3_close_v2(_db);
}

bool    SQLiteConnection::create(const std::string& workingPath, int version) {
    if (version <= 0)
        return false;

    if (!setUpWorkingfile(workingPath))
        return false;

    if (!execute(SQL::Schema)) {
        close();
        return false;
    }

    if (!execute("PRAGMA user_version = " + std::to_string(version) + ";")) {
        close();
        return false;
    }

    _savefilePath.clear();
    _dirty = false;

    return true;
}

bool    SQLiteConnection::open(const std::string& path, const std::string& workingPath) {
    if (isOpen() || path.empty() || workingPath.empty())
        return false;

    sqlite3* source = openDatabase(path, SQLITE_OPEN_READONLY);

    if (source == nullptr)
        return false;

    if (!setUpWorkingfile(workingPath)) {
        sqlite3_close(source);
        return false;
    }

    bool result = backupDatabase(source, _db);

    int closeResult = sqlite3_close(source);

    if (!result || closeResult != SQLITE_OK) {
        close();
        return false;
    }

    if (queryInt("PRAGMA application_id;") != APPLICATION_ID) {
        close();
        return false;
    }

    _savefilePath = path;
    _dirty = false;

    return true;
}

bool    SQLiteConnection::save() {
    if (!isOpen() || _savefilePath.empty())
        return false;

    sqlite3*    destination = openDatabase(_savefilePath, SQLITE_OPEN_READWRITE);

    if (destination == nullptr)
        return false;

    bool    result = backupDatabase(_db, destination);

    int closeResult = sqlite3_close(destination);

    if (!result || closeResult != SQLITE_OK)
        return false;

    _dirty = false;

    return true;
}

bool    SQLiteConnection::saveAs(const std::string& path) {
    if (!isOpen() || path.empty())
        return false;

    std::error_code error;

    auto status = std::filesystem::symlink_status(path, error);

    if (error && error != std::errc::no_such_file_or_directory)
        return false;

    if (status.type() != std::filesystem::file_type::not_found) {
        if (!_savefilePath.empty()) {
            error.clear();

            bool sameFile = std::filesystem::equivalent(path, _savefilePath, error);

            if (!error && sameFile)
                return save();
        }

        return false;
    }

    sqlite3* destination = openDatabase(path, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE);

    if (destination == nullptr)
        return false;

    bool result = backupDatabase(_db, destination);

    int closeResult = sqlite3_close(destination);

    if (!result || closeResult != SQLITE_OK) {
        if (closeResult == SQLITE_OK)
            std::filesystem::remove(path, error);

        return false;
    }

    _savefilePath = path;
    _dirty = false;

    return true;
}

bool    SQLiteConnection::close() {
    if (_db != nullptr) {
        if (sqlite3_close(_db) != SQLITE_OK)
            return false;

        _db = nullptr;
    }

    if (!_workingfilePath.empty()) {
        std::error_code error;

        std::filesystem::remove(_workingfilePath, error);

        if (error)
            return false;
    }

    _workingfilePath.clear();
    _savefilePath.clear();
    _dirty = false;

    return true;
}

int SQLiteConnection::getVersion() const {
    return queryInt("PRAGMA user_version;");
}

bool    SQLiteConnection::isOpen() const {
    return _db != nullptr;
}

bool    SQLiteConnection::isDirty() const {
    return _dirty;
}

std::string SQLiteConnection::getSavefilePath() const {
    return _savefilePath;
}

/* Private Member Functions */

bool    SQLiteConnection::execute(const std::string& command) const {
    if (_db == nullptr)
        return false;

    int result = sqlite3_exec(_db, command.c_str(), nullptr, nullptr, nullptr);

    return result == SQLITE_OK;
}

int SQLiteConnection::queryInt(const std::string& command) const {
    if (_db == nullptr)
        return -1;

    sqlite3_stmt* statement = nullptr;

    int result = sqlite3_prepare_v2(_db, command.c_str(), -1, &statement, nullptr);

    if (result != SQLITE_OK)
        return -1;

    int value = -1;

    if (sqlite3_step(statement) == SQLITE_ROW)
        value = sqlite3_column_int(statement, 0);

    sqlite3_finalize(statement);

    return value;
}

bool SQLiteConnection::configureConnection() const {
    if (!execute("PRAGMA foreign_keys = ON;"))
        return false;

    return queryInt("PRAGMA foreign_keys;") == 1;
}

bool    SQLiteConnection::backupDatabase(sqlite3* src, sqlite3* dst) {
    if (src == nullptr || dst == nullptr)
        return false;

    sqlite3_backup* backup = sqlite3_backup_init(dst, "main", src, "main");

    if (backup == nullptr)
        return false;

    int stepResult = sqlite3_backup_step(backup, -1);
    int finishResult = sqlite3_backup_finish(backup);

    return stepResult == SQLITE_DONE && finishResult == SQLITE_OK;
}

sqlite3* SQLiteConnection::openDatabase(const std::string& path, int flags) {
    sqlite3* database = nullptr;

    int result = sqlite3_open_v2(path.c_str(), &database, flags, nullptr);

    if (result != SQLITE_OK) {
        if (database != nullptr)
            sqlite3_close(database);
        
        return nullptr;
    }

    return database;
}

bool    SQLiteConnection::setUpWorkingfile(const std::string& path) {
    if (isOpen() || path.empty() || !_workingfilePath.empty())
        return false;

    std::error_code error;

    auto status = std::filesystem::symlink_status(path, error);

    if (error && error != std::errc::no_such_file_or_directory)
        return false;

    if (status.type() != std::filesystem::file_type::not_found)
        return false;

    _db = openDatabase(path, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE);

    if (_db == nullptr)
        return false;

    _workingfilePath = path;

    if (!configureConnection()) {
        close();
        return false;
    }

    return true;
}