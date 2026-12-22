BEGIN;

ALTER TABLE dryft.locations

ADD COLUMN carburant_depart NUMERIC(5,2)
    CHECK (carburant_depart BETWEEN 0 AND 100),

ADD COLUMN carburant_retour NUMERIC(5,2)
    CHECK (carburant_retour BETWEEN 0 AND 100),

ADD COLUMN etat_depart VARCHAR(30)
    CHECK (etat_depart IN (
        'BON_ETAT',
        'DOMMAGES_MINEURS',
        'DOMMAGES_MAJEURS'
    )),

ADD COLUMN etat_retour VARCHAR(30)
    CHECK (etat_retour IN (
        'BON_ETAT',
        'DOMMAGES_MINEURS',
        'DOMMAGES_MAJEURS'
    )),

ADD COLUMN observations_depart TEXT,

ADD COLUMN observations_retour TEXT;


-- Coherence de l'inspection au depart
ALTER TABLE dryft.locations
ADD CONSTRAINT chk_inspection_depart
CHECK (
    (
        carburant_depart IS NULL
        AND etat_depart IS NULL
        AND observations_depart IS NULL
    )
    OR
    (
        carburant_depart IS NOT NULL
        AND etat_depart IS NOT NULL
        AND date_depart IS NOT NULL
        AND km_depart IS NOT NULL
    )
);


-- Coherence de l'inspection au retour
ALTER TABLE dryft.locations
ADD CONSTRAINT chk_inspection_retour
CHECK (
    (
        carburant_retour IS NULL
        AND etat_retour IS NULL
        AND observations_retour IS NULL
    )
    OR
    (
        carburant_retour IS NOT NULL
        AND etat_retour IS NOT NULL
        AND date_retour_reelle IS NOT NULL
        AND km_retour IS NOT NULL
    )
);

COMMIT;