#include <gtest/gtest.h>
#include "persistence.h"
#include "domain.h"
#include <cstdio>

using namespace conlang;

TEST(RoundTrip, Basic) {
    const char* path = "/tmp/kilo/test_conlang.db";
    std::remove(path);
    Database db(path);
    db.open();
    int64_t sf = db.createSaveFile("TestSave");
    int64_t lang = db.createLanguage(sf, "L", "Latin");
    Word w; w.language_id = lang; w.lemma = "hello"; w.pos = "noun"; w.etymology = "old";
    int64_t wid = db.createWord(w);
    Sense s; s.word_id = wid; s.definition = "greeting"; s.gloss = "hi"; s.order_index = 0;
    int64_t sid = db.createSense(s);
    Translation t; t.sense_id = sid; t.target_lang = "en"; t.text = "hello"; t.order_index = 0;
    db.createTranslation(t);
    Example e; e.sense_id = sid; e.sentence = "hello world"; e.translation = "hi world"; e.order_index = 0;
    db.createExample(e);
    int64_t tid = db.createTag(sf, "basic");
    db.addWordTag(wid, tid);
    db.close();

    Database db2(path);
    db2.open();
    auto words = db2.listWords(lang);
    ASSERT_EQ(words.size(), 1u);
    EXPECT_EQ(words[0].lemma, "hello");
    EXPECT_EQ(words[0].pos, "noun");
    db2.close();
}
