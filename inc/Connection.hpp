#pragma once

#include <string>

/*
    Class used for interfacing SavefileManager with a specific savefile type
*/
class Connection {
    public:
        virtual ~Connection() = default;

        // File lifecycle contracts
        virtual bool    save() = 0;
        virtual bool    close() = 0;
        virtual bool    open(const std::string& path, const std::string& workingPath) = 0;
        virtual bool    saveAs(const std::string& path) = 0;
        virtual bool    create(const std::string& workingPath, int version) = 0;

        // File information contracts
        virtual int         getVersion() const = 0;
        virtual bool        isOpen() const = 0;
        virtual bool        isDirty() const = 0;
        virtual std::string getSavefilePath() const = 0;
};