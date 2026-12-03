#pragma once

#include <memory>
#include <string>

#include "Connection.hpp"

class SavefileManager {
    public:
        explicit SavefileManager(std::unique_ptr<Connection> connection);

        bool    create(const std::string& workingPath);
        bool    create(const std::string& workingPath, const std::string& path);

        bool    open(const std::string& path, const std::string& workingPath);

        bool    save();
        bool    saveAs(const std::string& path);

        bool    close();

        int     getVersion() const;
        bool    isOpen() const;
        bool    isDirty() const;
        bool    hasSavefile() const;

        std::string getSavefilePath() const;

    private:
        std::unique_ptr<Connection> _connection;

        static constexpr int    CURRENT_VERSION = 1;
};