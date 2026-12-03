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

bool    SavefileManager::create(const std::string& workingPath) {
    if (isOpen() || workingPath.empty())
        return false;

    return _connection->create(workingPath, CURRENT_VERSION);
}

bool    SavefileManager::create(const std::string& workingPath, const std::string& path) {
    if (path.empty())
        return false;

    if (!create(workingPath))
        return false;

    if (!saveAs(path)) {
        close();
        return false;
    }

    return true;
}

bool    SavefileManager::open(const std::string& path, const std::string& workingPath) {
    if (isOpen() || path.empty() || workingPath.empty())
        return false;

    if (!_connection->open(path, workingPath))
        return false;

    if (_connection->getVersion() != CURRENT_VERSION) {
        _connection->close();
        return false;
    }

    return true;
}

bool    SavefileManager::save() {
    if (!isOpen() || !hasSavefile())
        return false;

    return _connection->save();
}

bool    SavefileManager::saveAs(const std::string& path) {
    if (!isOpen() || path.empty())
        return false;

    return _connection->saveAs(path);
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

std::string SavefileManager::getSavefilePath() const {
    return _connection->getSavefilePath();
}

bool    SavefileManager::isDirty() const {
    return _connection->isDirty();
}

bool    SavefileManager::hasSavefile() const {
    return !getSavefilePath().empty();
}