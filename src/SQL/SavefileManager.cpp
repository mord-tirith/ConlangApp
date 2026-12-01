#include "SavefileManager.hpp"

#include <utility>
#include <stdexcept>

SavefileManager::SavefileManager(std::unique_ptr<Connection> connection): _connection(std::move(connection)) {
    if (_connection == nullptr) {
        throw std::invalid_argument(
            "SavefileManager requires a valid Connection."
        );
    }
}

bool    SavefileManager::create(const std::string& path) {
    if (isOpen() || path.empty())
        return false;

    return _connection->create(path, CURRENT_VERSION);
}

bool    SavefileManager::open(const std::string& path) {
    if (isOpen() || path.empty())
        return false;

    if (!_connection->open(path))
        return false;

    if (_connection->getVersion() != CURRENT_VERSION) {
        _connection->close();
        return false;
    }

    return true;
}

bool    SavefileManager::save() {
    if (!isOpen())
        return false;

    return _connection->save();
}

bool    SavefileManager::close() {
    return _connection->close();
}

bool    SavefileManager::isOpen() const {
    return _connection->isOpen();
}

int    SavefileManager::getVersion() const {
    return _connection->getVersion();
}

bool    SavefileManager::isDirty() const {
    return _connection->isDirty();
}