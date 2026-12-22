BEGIN;

CREATE TABLE dryft.maintenances (
    id BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,

    vehicule_id BIGINT NOT NULL
        REFERENCES dryft.vehicules(id),

    technicien_id BIGINT
        REFERENCES dryft.utilisateurs(id),

    type_maintenance VARCHAR(30) NOT NULL CHECK (
        type_maintenance IN (
            'PREVENTIVE',
            'CORRECTIVE',
            'CONTROLE_TECHNIQUE'
        )
    ),

    description TEXT NOT NULL,

    date_prevue DATE,
    km_prevu INT CHECK (km_prevu >= 0),

    date_debut TIMESTAMPTZ,
    date_fin TIMESTAMPTZ,

    kilometrage_intervention INT
        CHECK (kilometrage_intervention >= 0),

    cout BIGINT NOT NULL DEFAULT 0 CHECK (cout >= 0),

    statut VARCHAR(20) NOT NULL DEFAULT 'PLANIFIEE'
        CHECK (
            statut IN (
                'PLANIFIEE',
                'EN_COURS',
                'TERMINEE',
                'ANNULEE'
            )
        ),

    observations TEXT,

    date_creation TIMESTAMPTZ NOT NULL
        DEFAULT CURRENT_TIMESTAMP,

    CHECK (date_prevue IS NOT NULL OR km_prevu IS NOT NULL),

    CHECK (
        date_fin IS NULL OR
        (date_debut IS NOT NULL AND date_fin >= date_debut)
    ),

    CHECK (
        (statut = 'PLANIFIEE' AND date_debut IS NULL AND date_fin IS NULL)
        OR
        (statut = 'EN_COURS' AND date_debut IS NOT NULL AND date_fin IS NULL)
        OR
        (statut = 'TERMINEE' AND date_debut IS NOT NULL AND date_fin IS NOT NULL
            AND kilometrage_intervention IS NOT NULL)
        OR
        (statut = 'ANNULEE' AND date_debut IS NULL AND date_fin IS NULL)
    )
);

CREATE INDEX idx_maintenances_vehicule
    ON dryft.maintenances(vehicule_id);

CREATE INDEX idx_maintenances_statut
    ON dryft.maintenances(statut);

CREATE UNIQUE INDEX idx_maintenance_active
    ON dryft.maintenances(vehicule_id)
    WHERE statut = 'EN_COURS';

CREATE VIEW dryft.v_maintenances_a_prevoir AS
SELECT
    m.id,
    v.immatriculation,
    v.marque,
    v.modele,
    v.kilometrage,
    m.type_maintenance,
    m.description,
    m.date_prevue,
    m.km_prevu,

    CASE
        WHEN m.date_prevue <= CURRENT_DATE
          OR m.km_prevu <= v.kilometrage
        THEN 'A_EFFECTUER'
        ELSE 'PLANIFIEE'
    END AS alerte

FROM dryft.maintenances m
JOIN dryft.vehicules v ON v.id = m.vehicule_id
WHERE m.statut = 'PLANIFIEE';

COMMIT;