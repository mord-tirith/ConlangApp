------------------
---Project Wide---
------------------
-- POS inventory
CREATE TABLE parts_of_speech(
    id INTEGER PRIMARY KEY,
    name TEXT NOT NULL UNIQUE,

    CHECK (length(name) > 0)
) STRICT;

-- Meta
PRAGMA user_version = 1;
PRAGMA application_id = 0x434F4E4C;


---------------
---Languages---
---------------

CREATE TABLE languages (
    id INTEGER PRIMARY KEY,
    name TEXT NOT NULL,
    description TEXT
) STRICT;

-- Inventory relationship tables
CREATE TABLE inventory_items (
    id INTEGER PRIMARY KEY,
    ipa TEXT NOT NULL UNIQUE
) STRICT;

CREATE TABLE romanizing_items(
    id INTEGER PRIMARY KEY,
    romanization TEXT NOT NULL UNIQUE
) STRICT;

CREATE TABLE language_inventory(
    language_id INTEGER NOT NULL,
    inventory_item_id INTEGER NOT NULL,

    FOREIGN KEY (language_id)
        REFERENCES languages(id)
        ON DELETE CASCADE,

    FOREIGN KEY (inventory_item_id)
        REFERENCES inventory_items(id)
        ON DELETE CASCADE,

    PRIMARY KEY (language_id, inventory_item_id)
) STRICT;

CREATE TABLE romanization_mappings(
    language_id INTEGER NOT NULL,
    inventory_item_id INTEGER NOT NULL,
    romanizing_item_id INTEGER NOT NULL,

    FOREIGN KEY (language_id, inventory_item_id)
        REFERENCES language_inventory(
            language_id, inventory_item_id
        )
        ON DELETE CASCADE,

    FOREIGN KEY (romanizing_item_id)
        REFERENCES romanizing_items(id)
        ON DELETE CASCADE,

    PRIMARY KEY (
        language_id,
        inventory_item_id,
        romanizing_item_id
    )
) STRICT;

-- Lineage relationship table
CREATE TABLE language_lineage (
    parent_id INTEGER NOT NULL,
    daughter_id INTEGER NOT NULL,

    FOREIGN KEY (parent_id)
        REFERENCES languages(id)
        ON DELETE CASCADE,

    FOREIGN KEY (daughter_id)
        REFERENCES languages(id)
        ON DELETE CASCADE,

    PRIMARY KEY (parent_id, daughter_id),

    CHECK (parent_id != daughter_id)
) STRICT;

-- POS
CREATE TABLE language_pos (
    language_id INTEGER NOT NULL,
    pos_id INTEGER NOT NULL,

    FOREIGN KEY (language_id)
        REFERENCES languages(id)
        ON DELETE CASCADE,

    FOREIGN KEY (pos_id)
        REFERENCES parts_of_speech(id)
        ON DELETE CASCADE,

    PRIMARY KEY (language_id, pos_id)
) STRICT;

----------------------
---Words and Senses---
----------------------
-- Base tables
CREATE TABLE words (
    id INTEGER PRIMARY KEY,
    romanization TEXT NOT NULL UNIQUE,

    CHECK (length(romanization) > 0)
) STRICT;

CREATE TABLE senses (
    id INTEGER PRIMARY KEY,
    meaning TEXT NOT NULL UNIQUE,

    CHECK (length(meaning) > 0)
) STRICT;

-- Word in context of language table
CREATE TABLE word_contexts (
    id INTEGER PRIMARY KEY,

    word_id INTEGER NOT NULL,
    language_id INTEGER,

    pronunciation_mode INTEGER NOT NULL DEFAULT 0,
    pronunciation_text TEXT,

    etymology TEXT,

    status INTEGER NOT NULL DEFAULT 0,
    dirty_flags INTEGER NOT NULL DEFAULT 0,

    FOREIGN KEY (word_id)
        REFERENCES words(id),

    FOREIGN KEY (language_id)
        REFERENCES languages(id)
        ON DELETE SET NULL,

    CHECK (pronunciation_mode IN (0, 1, 2)),
    CHECK (status IN (0, 1, 2, 3)),
    CHECK (dirty_flags BETWEEN 0 AND 31)
) STRICT;

CREATE TABLE word_pronunciation_items (
    word_context_id INTEGER NOT NULL,
    position INTEGER NOT NULL,
    inventory_item_id INTEGER NOT NULL,

    FOREIGN KEY (word_context_id)
        REFERENCES word_contexts(id)
        ON DELETE CASCADE,

    FOREIGN KEY (inventory_item_id)
        REFERENCES inventory_items(id),

    PRIMARY KEY (word_context_id, position),

    CHECK (position >= 0)
) STRICT;

-- Etymology roots relationships
CREATE TABLE roots (
    word_context_id INTEGER NOT NULL,
    root_context_id INTEGER NOT NULL,
    position INTEGER NOT NULL,

    FOREIGN KEY (word_context_id)
        REFERENCES word_contexts(id)
        ON DELETE CASCADE,

    FOREIGN KEY (root_context_id)
        REFERENCES word_contexts(id)

    PRIMARY KEY (word_context_id, position),

    CHECK (position >= 0),
    CHECK (word_context_id != root_context_id)
) STRICT;

-- Examples
CREATE TABLE word_examples (
    id INTEGER PRIMARY KEY,
    word_context_id INTEGER NOT NULL,

    original_text TEXT NOT NULL,
    translated_text TEXT,

    FOREIGN KEY (word_context_id)
        REFERENCES word_contexts(id)
        ON DELETE CASCADE
) STRICT;

-- Sense in context of word table
CREATE TABLE sense_contexts (
    id INTEGER PRIMARY KEY,

    sense_id INTEGER NOT NULL,
    word_context_id INTEGER NOT NULL,

    pos_id INTEGER,
    position INTEGER NOT NULL,

    description TEXT,

    FOREIGN KEY (sense_id)
        REFERENCES senses(id),

    FOREIGN KEY (word_context_id)
        REFERENCES word_contexts(id)
        ON DELETE CASCADE,

    FOREIGN KEY (pos_id)
        REFERENCES parts_of_speech(id)
        ON DELETE SET NULL,

    UNIQUE (word_context_id, position),

    CHECK (position >= 0)
) STRICT;