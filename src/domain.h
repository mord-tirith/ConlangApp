#ifndef CONLANG_DOMAIN_H
#define CONLANG_DOMAIN_H

#include <string>
#include <vector>
#include <optional>
#include <cstdint>

namespace conlang {

struct SaveFile {
    int64_t id = 0;
    std::string name;
    std::string path;
    std::string created_at;
    std::string modified_at;
};

struct Language {
    int64_t id = 0;
    int64_t savefile_id = 0;
    std::string name;
    std::string script;
    std::string created_at;
};

struct Tag {
    int64_t id = 0;
    int64_t savefile_id = 0;
    std::string name;
};

struct Translation {
    int64_t id = 0;
    int64_t sense_id = 0;
    std::string target_lang;
    std::string text;
    int order_index = 0;
};

struct Example {
    int64_t id = 0;
    int64_t sense_id = 0;
    std::string sentence;
    std::string translation;
    int order_index = 0;
};

struct Sense {
    int64_t id = 0;
    int64_t word_id = 0;
    std::string definition;
    std::string gloss;
    int order_index = 0;
    std::vector<Translation> translations;
    std::vector<Example> examples;
};

struct Word {
    int64_t id = 0;
    int64_t language_id = 0;
    std::string lemma;
    std::string pos;
    std::string etymology;
    std::string created_at;
    std::string modified_at;
    std::vector<Sense> senses;
    std::vector<int64_t> tag_ids;
};

} // namespace conlang

#endif
