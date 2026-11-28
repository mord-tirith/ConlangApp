#ifndef CONLANG_PERSISTENCE_H
#define CONLANG_PERSISTENCE_H

#include "domain.h"
#include <sqlite3.h>
#include <mutex>
#include <string>

namespace conlang {

class Database {
public:
    explicit Database(const std::string& path);
    ~Database();

    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    void open();
    void close();
    bool isOpen() const;

    int64_t createSaveFile(const std::string& name);
    std::optional<SaveFile> getSaveFile(int64_t id);

    int64_t createLanguage(int64_t savefile_id, const std::string& name, const std::string& script);
    std::vector<Language> listLanguages(int64_t savefile_id);

    int64_t createWord(const Word& w);
    std::optional<Word> getWord(int64_t id);
    std::vector<Word> listWords(int64_t language_id);

    int64_t createSense(const Sense& s);
    int64_t createTranslation(const Translation& t);
    int64_t createExample(const Example& e);

    int64_t createTag(int64_t savefile_id, const std::string& name);
    std::vector<Tag> listTags(int64_t savefile_id);
    void addWordTag(int64_t word_id, int64_t tag_id);

    int getUserVersion();
    void setUserVersion(int v);

private:
    std::string path_;
    sqlite3* db_ = nullptr;
    mutable std::mutex mutex_;
    void exec(const std::string& sql);
    void createSchema();
};

} // namespace conlang

#endif
