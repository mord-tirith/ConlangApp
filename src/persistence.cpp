#include "persistence.h"
#include <stdexcept>
#include <vector>

namespace conlang {

Database::Database(const std::string& path) : path_(path) {}

Database::~Database() { close(); }

void Database::open() {
    std::lock_guard<std::mutex> lk(mutex_);
    if (db_) return;
    if (sqlite3_open(path_.c_str(), &db_) != SQLITE_OK) {
        std::string err = sqlite3_errmsg(db_);
        sqlite3_close(db_);
        db_ = nullptr;
        throw std::runtime_error("Failed to open DB: " + err);
    }
    createSchema();
}

void Database::close() {
    std::lock_guard<std::mutex> lk(mutex_);
    if (db_) { sqlite3_close(db_); db_ = nullptr; }
}

bool Database::isOpen() const {
    std::lock_guard<std::mutex> lk(mutex_);
    return db_ != nullptr;
}

void Database::exec(const std::string& sql) {
    char* err = nullptr;
    if (sqlite3_exec(db_, sql.c_str(), nullptr, nullptr, &err) != SQLITE_OK) {
        std::string msg = err ? err : "unknown";
        sqlite3_free(err);
        throw std::runtime_error("SQL error: " + msg);
    }
}

void Database::createSchema() {
    exec("PRAGMA foreign_keys = ON;");
    exec(R"(
CREATE TABLE IF NOT EXISTS savefile (id INTEGER PRIMARY KEY, name TEXT NOT NULL, path TEXT, created_at TEXT, modified_at TEXT);
CREATE TABLE IF NOT EXISTS language (id INTEGER PRIMARY KEY, savefile_id INTEGER NOT NULL REFERENCES savefile(id) ON DELETE CASCADE, name TEXT NOT NULL, script TEXT, created_at TEXT);
CREATE TABLE IF NOT EXISTS tag (id INTEGER PRIMARY KEY, savefile_id INTEGER NOT NULL REFERENCES savefile(id) ON DELETE CASCADE, name TEXT NOT NULL, UNIQUE(savefile_id,name));
CREATE TABLE IF NOT EXISTS word (id INTEGER PRIMARY KEY, language_id INTEGER NOT NULL REFERENCES language(id) ON DELETE CASCADE, lemma TEXT NOT NULL, pos TEXT, etymology TEXT, created_at TEXT, modified_at TEXT);
CREATE TABLE IF NOT EXISTS sense (id INTEGER PRIMARY KEY, word_id INTEGER NOT NULL REFERENCES word(id) ON DELETE CASCADE, definition TEXT, gloss TEXT, order_index INTEGER DEFAULT 0);
CREATE TABLE IF NOT EXISTS translation (id INTEGER PRIMARY KEY, sense_id INTEGER NOT NULL REFERENCES sense(id) ON DELETE CASCADE, target_lang TEXT, text TEXT, order_index INTEGER DEFAULT 0);
CREATE TABLE IF NOT EXISTS example (id INTEGER PRIMARY KEY, sense_id INTEGER NOT NULL REFERENCES sense(id) ON DELETE CASCADE, sentence TEXT, translation TEXT, order_index INTEGER DEFAULT 0);
CREATE TABLE IF NOT EXISTS word_tag (word_id INTEGER NOT NULL REFERENCES word(id) ON DELETE CASCADE, tag_id INTEGER NOT NULL REFERENCES tag(id) ON DELETE CASCADE, PRIMARY KEY(word_id,tag_id));
CREATE TABLE IF NOT EXISTS meta (key TEXT PRIMARY KEY, value TEXT);
)");
    // ensure user_version
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db_, "INSERT OR IGNORE INTO meta(key,value) VALUES('user_version','1')", -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_step(stmt);
        sqlite3_finalize(stmt);
    }
}

int64_t Database::createSaveFile(const std::string& name) {
    std::lock_guard<std::mutex> lk(mutex_);
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(db_, "INSERT INTO savefile(name,path,created_at,modified_at) VALUES(?,?,datetime('now'),datetime('now'))", -1, &stmt, nullptr);
    sqlite3_bind_text(stmt, 1, name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 2, path_.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_step(stmt);
    int64_t id = sqlite3_last_insert_rowid(db_);
    sqlite3_finalize(stmt);
    return id;
}

std::optional<SaveFile> Database::getSaveFile(int64_t id) {
    std::lock_guard<std::mutex> lk(mutex_);
    sqlite3_stmt* stmt;
    std::optional<SaveFile> res;
    if (sqlite3_prepare_v2(db_, "SELECT id,name,path,created_at,modified_at FROM savefile WHERE id=?", -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_int64(stmt, 1, id);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            SaveFile sf;
            sf.id = sqlite3_column_int64(stmt, 0);
            sf.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
            const unsigned char* p = sqlite3_column_text(stmt, 2); sf.path = p ? reinterpret_cast<const char*>(p) : "";
            const unsigned char* c = sqlite3_column_text(stmt, 3); sf.created_at = c ? reinterpret_cast<const char*>(c) : "";
            const unsigned char* m = sqlite3_column_text(stmt, 4); sf.modified_at = m ? reinterpret_cast<const char*>(m) : "";
            res = sf;
        }
        sqlite3_finalize(stmt);
    }
    return res;
}

int64_t Database::createLanguage(int64_t savefile_id, const std::string& name, const std::string& script) {
    std::lock_guard<std::mutex> lk(mutex_);
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(db_, "INSERT INTO language(savefile_id,name,script,created_at) VALUES(?,?,?,datetime('now'))", -1, &stmt, nullptr);
    sqlite3_bind_int64(stmt, 1, savefile_id);
    sqlite3_bind_text(stmt, 2, name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, script.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_step(stmt);
    int64_t id = sqlite3_last_insert_rowid(db_);
    sqlite3_finalize(stmt);
    return id;
}

std::vector<Language> Database::listLanguages(int64_t savefile_id) {
    std::lock_guard<std::mutex> lk(mutex_);
    std::vector<Language> out;
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db_, "SELECT id,savefile_id,name,script,created_at FROM language WHERE savefile_id=?", -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_int64(stmt, 1, savefile_id);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            Language l;
            l.id = sqlite3_column_int64(stmt, 0);
            l.savefile_id = sqlite3_column_int64(stmt, 1);
            l.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            const unsigned char* s = sqlite3_column_text(stmt, 3); l.script = s ? reinterpret_cast<const char*>(s) : "";
            const unsigned char* c = sqlite3_column_text(stmt, 4); l.created_at = c ? reinterpret_cast<const char*>(c) : "";
            out.push_back(l);
        }
        sqlite3_finalize(stmt);
    }
    return out;
}

int64_t Database::createWord(const Word& w) {
    std::lock_guard<std::mutex> lk(mutex_);
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(db_, "INSERT INTO word(language_id,lemma,pos,etymology,created_at,modified_at) VALUES(?,?,?,?,datetime('now'),datetime('now'))", -1, &stmt, nullptr);
    sqlite3_bind_int64(stmt, 1, w.language_id);
    sqlite3_bind_text(stmt, 2, w.lemma.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, w.pos.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 4, w.etymology.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_step(stmt);
    int64_t id = sqlite3_last_insert_rowid(db_);
    sqlite3_finalize(stmt);
    return id;
}

std::optional<Word> Database::getWord(int64_t id) {
    std::lock_guard<std::mutex> lk(mutex_);
    sqlite3_stmt* stmt;
    std::optional<Word> res;
    if (sqlite3_prepare_v2(db_, "SELECT id,language_id,lemma,pos,etymology,created_at,modified_at FROM word WHERE id=?", -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_int64(stmt, 1, id);
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            Word w;
            w.id = sqlite3_column_int64(stmt, 0);
            w.language_id = sqlite3_column_int64(stmt, 1);
            w.lemma = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            const unsigned char* p = sqlite3_column_text(stmt, 3); w.pos = p ? reinterpret_cast<const char*>(p) : "";
            const unsigned char* e = sqlite3_column_text(stmt, 4); w.etymology = e ? reinterpret_cast<const char*>(e) : "";
            const unsigned char* c = sqlite3_column_text(stmt, 5); w.created_at = c ? reinterpret_cast<const char*>(c) : "";
            const unsigned char* m = sqlite3_column_text(stmt, 6); w.modified_at = m ? reinterpret_cast<const char*>(m) : "";
            res = w;
        }
        sqlite3_finalize(stmt);
    }
    return res;
}

std::vector<Word> Database::listWords(int64_t language_id) {
    std::lock_guard<std::mutex> lk(mutex_);
    std::vector<Word> out;
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db_, "SELECT id,language_id,lemma,pos,etymology,created_at,modified_at FROM word WHERE language_id=?", -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_int64(stmt, 1, language_id);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            Word w;
            w.id = sqlite3_column_int64(stmt, 0);
            w.language_id = sqlite3_column_int64(stmt, 1);
            w.lemma = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            const unsigned char* p = sqlite3_column_text(stmt, 3); w.pos = p ? reinterpret_cast<const char*>(p) : "";
            const unsigned char* e = sqlite3_column_text(stmt, 4); w.etymology = e ? reinterpret_cast<const char*>(e) : "";
            const unsigned char* c = sqlite3_column_text(stmt, 5); w.created_at = c ? reinterpret_cast<const char*>(c) : "";
            const unsigned char* m = sqlite3_column_text(stmt, 6); w.modified_at = m ? reinterpret_cast<const char*>(m) : "";
            out.push_back(w);
        }
        sqlite3_finalize(stmt);
    }
    return out;
}

int64_t Database::createSense(const Sense& s) {
    std::lock_guard<std::mutex> lk(mutex_);
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(db_, "INSERT INTO sense(word_id,definition,gloss,order_index) VALUES(?,?,?,?)", -1, &stmt, nullptr);
    sqlite3_bind_int64(stmt, 1, s.word_id);
    sqlite3_bind_text(stmt, 2, s.definition.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, s.gloss.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 4, s.order_index);
    sqlite3_step(stmt);
    int64_t id = sqlite3_last_insert_rowid(db_);
    sqlite3_finalize(stmt);
    return id;
}

int64_t Database::createTranslation(const Translation& t) {
    std::lock_guard<std::mutex> lk(mutex_);
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(db_, "INSERT INTO translation(sense_id,target_lang,text,order_index) VALUES(?,?,?,?)", -1, &stmt, nullptr);
    sqlite3_bind_int64(stmt, 1, t.sense_id);
    sqlite3_bind_text(stmt, 2, t.target_lang.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, t.text.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 4, t.order_index);
    sqlite3_step(stmt);
    int64_t id = sqlite3_last_insert_rowid(db_);
    sqlite3_finalize(stmt);
    return id;
}

int64_t Database::createExample(const Example& e) {
    std::lock_guard<std::mutex> lk(mutex_);
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(db_, "INSERT INTO example(sense_id,sentence,translation,order_index) VALUES(?,?,?,?)", -1, &stmt, nullptr);
    sqlite3_bind_int64(stmt, 1, e.sense_id);
    sqlite3_bind_text(stmt, 2, e.sentence.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_text(stmt, 3, e.translation.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(stmt, 4, e.order_index);
    sqlite3_step(stmt);
    int64_t id = sqlite3_last_insert_rowid(db_);
    sqlite3_finalize(stmt);
    return id;
}

int64_t Database::createTag(int64_t savefile_id, const std::string& name) {
    std::lock_guard<std::mutex> lk(mutex_);
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(db_, "INSERT INTO tag(savefile_id,name) VALUES(?,?)", -1, &stmt, nullptr);
    sqlite3_bind_int64(stmt, 1, savefile_id);
    sqlite3_bind_text(stmt, 2, name.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_step(stmt);
    int64_t id = sqlite3_last_insert_rowid(db_);
    sqlite3_finalize(stmt);
    return id;
}

std::vector<Tag> Database::listTags(int64_t savefile_id) {
    std::lock_guard<std::mutex> lk(mutex_);
    std::vector<Tag> out;
    sqlite3_stmt* stmt;
    if (sqlite3_prepare_v2(db_, "SELECT id,savefile_id,name FROM tag WHERE savefile_id=?", -1, &stmt, nullptr) == SQLITE_OK) {
        sqlite3_bind_int64(stmt, 1, savefile_id);
        while (sqlite3_step(stmt) == SQLITE_ROW) {
            Tag t;
            t.id = sqlite3_column_int64(stmt, 0);
            t.savefile_id = sqlite3_column_int64(stmt, 1);
            t.name = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
            out.push_back(t);
        }
        sqlite3_finalize(stmt);
    }
    return out;
}

void Database::addWordTag(int64_t word_id, int64_t tag_id) {
    std::lock_guard<std::mutex> lk(mutex_);
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(db_, "INSERT OR IGNORE INTO word_tag(word_id,tag_id) VALUES(?,?)", -1, &stmt, nullptr);
    sqlite3_bind_int64(stmt, 1, word_id);
    sqlite3_bind_int64(stmt, 2, tag_id);
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);
}

int Database::getUserVersion() {
    std::lock_guard<std::mutex> lk(mutex_);
    sqlite3_stmt* stmt;
    int v = 0;
    if (sqlite3_prepare_v2(db_, "SELECT value FROM meta WHERE key='user_version'", -1, &stmt, nullptr) == SQLITE_OK) {
        if (sqlite3_step(stmt) == SQLITE_ROW) {
            v = std::stoi(reinterpret_cast<const char*>(sqlite3_column_text(stmt, 0)));
        }
        sqlite3_finalize(stmt);
    }
    return v;
}

void Database::setUserVersion(int v) {
    std::lock_guard<std::mutex> lk(mutex_);
    sqlite3_stmt* stmt;
    sqlite3_prepare_v2(db_, "UPDATE meta SET value=? WHERE key='user_version'", -1, &stmt, nullptr);
    std::string s = std::to_string(v);
    sqlite3_bind_text(stmt, 1, s.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_step(stmt);
    sqlite3_finalize(stmt);
}

} // namespace conlang
