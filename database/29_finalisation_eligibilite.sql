BEGIN;

DROP FUNCTION dryft.enregistrer_client(
    TEXT,
    BIGINT,
    TEXT,
    TEXT,
    TEXT,
    TEXT,
    DATE,
    TEXT,
    TEXT,
    TEXT
);

COMMIT;