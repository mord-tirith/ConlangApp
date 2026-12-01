#pragma once

#include <string>

#include "Connection.hpp"

struct sqlite3;

class SQLiteConnection : public Connection {
    public:
        SQLiteConnection() = default;
        ~SQLiteConnection() override;

        bool    save() override;
        bool    open(const std::string& path) override;
        bool    close() override;
        bool    create(const std::string& path, int version) override;

        int     getVersion() const override;
        bool    isOpen() const override;
        bool    isDirty() const override;

        SQLiteConnection(SQLiteConnection&&) = delete;
        SQLiteConnection(const SQLiteConnection&) = delete;
        SQLiteConnection& operator=(const SQLiteConnection&) = delete;
        SQLiteConnection& operator=(SQLiteConnection&&) = delete;

    private:
        sqlite3*    _db = nullptr;

        std::string _savefilePath;
        std::string _workingfilePath;

        bool    _dirty = false;
};