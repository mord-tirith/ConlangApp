#pragma once

#include <string>

#include "Connection.hpp"

struct sqlite3;

class SQLiteConnection : public Connection {
    public:
        SQLiteConnection() = default;
        ~SQLiteConnection() override;

        bool    save() override;
        bool    saveAs(const std::string& path) override;
        bool    open(const std::string& path, const std::string& workingPath) override;
        bool    close() override;
        bool    create(const std::string& workingPath, int version) override;

        int     getVersion() const override;
        bool    isOpen() const override;
        bool    isDirty() const override;

        std::string getSavefilePath() const override;

        SQLiteConnection(SQLiteConnection&&) = delete;
        SQLiteConnection(const SQLiteConnection&) = delete;
        SQLiteConnection& operator=(const SQLiteConnection&) = delete;
        SQLiteConnection& operator=(SQLiteConnection&&) = delete;

    private:
        sqlite3*    _db = nullptr;

        std::string _savefilePath;
        std::string _workingfilePath;

        bool    _dirty = false;

        int     queryInt(const std::string& command) const;
        bool    execute(const std::string& command) const;
        bool    configureConnection() const;
        bool    setUpWorkingfile(const std::string& path);

        static bool backupDatabase(sqlite3* source, sqlite3* destination);
        static sqlite3* openDatabase(const std::string& path, int flags);
};

