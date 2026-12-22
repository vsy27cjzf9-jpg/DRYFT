BEGIN;

CREATE TABLE dryft.factures (
    id BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    numero_facture VARCHAR(50) NOT NULL UNIQUE,

    location_id BIGINT NOT NULL UNIQUE
        REFERENCES dryft.locations(id),

    date_emission TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,

    montant_base BIGINT NOT NULL CHECK (montant_base >= 0),
    supplement_km BIGINT NOT NULL DEFAULT 0 CHECK (supplement_km >= 0),
    penalite BIGINT NOT NULL DEFAULT 0 CHECK (penalite >= 0),
    remise BIGINT NOT NULL DEFAULT 0 CHECK (remise >= 0),
    taxe BIGINT NOT NULL DEFAULT 0 CHECK (taxe >= 0),

    montant_total BIGINT GENERATED ALWAYS AS (
        montant_base + supplement_km + penalite - remise + taxe
    ) STORED,

    CHECK (remise <= montant_base + supplement_km + penalite)
);

CREATE TABLE dryft.paiements (
    id BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,

    facture_id BIGINT NOT NULL
        REFERENCES dryft.factures(id),

    montant BIGINT NOT NULL CHECK (montant > 0),

    mode_paiement VARCHAR(30) NOT NULL CHECK (
        mode_paiement IN (
            'ESPECES',
            'CARTE_BANCAIRE',
            'VIREMENT',
            'CHEQUE'
        )
    ),

    reference VARCHAR(100),

    date_paiement TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP
);

CREATE INDEX idx_paiements_facture
    ON dryft.paiements(facture_id);

CREATE VIEW dryft.v_factures_paiement AS
SELECT
    f.id,
    f.numero_facture,
    f.location_id,
    f.date_emission,
    f.montant_total,

    COALESCE(SUM(p.montant), 0) AS montant_paye,

    f.montant_total - COALESCE(SUM(p.montant), 0)
        AS reste_a_payer,

    CASE
        WHEN COALESCE(SUM(p.montant), 0) >= f.montant_total
            THEN 'PAYEE'
        WHEN COALESCE(SUM(p.montant), 0) = 0
            THEN 'NON_PAYEE'
        ELSE 'PARTIELLEMENT_PAYEE'
    END AS statut

FROM dryft.factures f
LEFT JOIN dryft.paiements p ON p.facture_id = f.id
GROUP BY f.id;

COMMIT;