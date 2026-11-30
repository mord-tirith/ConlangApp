CREATE TABLE languages (
    id INTEGER PRIMARY KEY,
    name TEXT,
    description TEXT
) STRICT;

CREATE TABLE words(
    id INTEGER PRIMARY KEY,
    language_id INTEGER,
    romanization TEXT,

    FOREIGN KEY (language_id)
        REFERENCES languages(id)
) STRICT;