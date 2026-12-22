BEGIN;

CREATE TABLE dryft.releves_telemetriques (
    id BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,

    vehicule_id BIGINT NOT NULL
        REFERENCES dryft.vehicules(id),

    date_releve TIMESTAMPTZ NOT NULL,

    date_reception TIMESTAMPTZ NOT NULL
        DEFAULT CURRENT_TIMESTAMP,

    kilometrage INT NOT NULL CHECK (kilometrage >= 0),

    vitesse NUMERIC(5,2) CHECK (vitesse >= 0),

    regime_moteur INT CHECK (regime_moteur >= 0),

    niveau_carburant NUMERIC(5,2)
        CHECK (niveau_carburant BETWEEN 0 AND 100),

    temperature_moteur NUMERIC(5,2),

    latitude NUMERIC(9,6)
        CHECK (latitude BETWEEN -90 AND 90),

    longitude NUMERIC(9,6)
        CHECK (longitude BETWEEN -180 AND 180),

    code_defaut VARCHAR(10),

    trame_brute BYTEA NOT NULL
        CHECK (octet_length(trame_brute) > 0),

    source VARCHAR(20) NOT NULL DEFAULT 'SIMULATEUR'
        CHECK (source IN ('SIMULATEUR', 'BOITIER_OBD')),

    CHECK (
        (latitude IS NULL AND longitude IS NULL)
        OR
        (latitude IS NOT NULL AND longitude IS NOT NULL)
    )
);

CREATE INDEX idx_telemetrie_vehicule_date
    ON dryft.releves_telemetriques(
        vehicule_id,
        date_releve DESC,
        id DESC
    );

CREATE VIEW dryft.v_derniers_releves AS
SELECT DISTINCT ON (r.vehicule_id)
    r.id,
    r.vehicule_id,
    v.immatriculation,
    v.marque,
    v.modele,
    r.date_releve,
    r.kilometrage,
    r.vitesse,
    r.regime_moteur,
    r.niveau_carburant,
    r.temperature_moteur,
    r.latitude,
    r.longitude,
    r.code_defaut,
    r.source

FROM dryft.releves_telemetriques r
JOIN dryft.vehicules v ON v.id = r.vehicule_id

ORDER BY
    r.vehicule_id,
    r.date_releve DESC,
    r.id DESC;

COMMIT;