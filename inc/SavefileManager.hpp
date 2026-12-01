#pragma once

#include <memory>
#include <string>

#include "Connection.hpp"

class SavefileManager {
    public:
        explicit SavefileManager(std::unique_ptr<Connection> connection);

        bool    create(const std::string& path);
        bool    open(const std::string& path);
        bool    save();
        bool    close();

        int     getVersion() const;
        bool    isOpen() const;
        bool    isDirty() const;

    private:
        std::unique_ptr<Connection> _connection;

        static constexpr int    CURRENT_VERSION = 1;
};