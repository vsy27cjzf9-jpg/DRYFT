BEGIN;

-- Extension pour empêcher les réservations qui se chevauchent
CREATE EXTENSION IF NOT EXISTS btree_gist;

-- Réservations
CREATE TABLE dryft.reservations (
    id BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,

    client_id BIGINT NOT NULL,
    vehicule_id BIGINT NOT NULL,

    date_debut TIMESTAMPTZ NOT NULL,
    date_fin TIMESTAMPTZ NOT NULL,

    statut VARCHAR(20) NOT NULL DEFAULT 'EN_ATTENTE'
        CHECK (statut IN (
            'EN_ATTENTE',
            'CONFIRMEE',
            'ANNULEE',
            'CONVERTIE',
            'EXPIREE'
        )),

    date_creation TIMESTAMPTZ NOT NULL
        DEFAULT CURRENT_TIMESTAMP,

    CHECK (date_fin > date_debut),

    UNIQUE (id, vehicule_id),

    FOREIGN KEY (client_id)
        REFERENCES dryft.clients(id)
        ON DELETE RESTRICT,

    FOREIGN KEY (vehicule_id)
        REFERENCES dryft.vehicules(id)
        ON DELETE RESTRICT,

    -- Interdire deux réservations confirmées qui se chevauchent
    CONSTRAINT excl_reservations_chevauchement
        EXCLUDE USING GIST (
            vehicule_id WITH =,
            tstzrange(date_debut, date_fin, '[)') WITH &&
        )
        WHERE (statut IN ('CONFIRMEE', 'CONVERTIE'))
);

-- Contrats de location
CREATE TABLE dryft.locations (
    id BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,

    numero_contrat VARCHAR(50) NOT NULL UNIQUE,

    reservation_id BIGINT NOT NULL UNIQUE,
    vehicule_id BIGINT NOT NULL,

    date_depart TIMESTAMPTZ,
    date_retour_reelle TIMESTAMPTZ,

    km_depart INT CHECK (km_depart >= 0),
    km_retour INT CHECK (km_retour >= 0),

    statut VARCHAR(20) NOT NULL DEFAULT 'PREPAREE'
        CHECK (statut IN (
            'PREPAREE',
            'ACTIVE',
            'CLOTUREE',
            'ANNULEE'
        )),

    -- Tarifs figés au moment du contrat
    tarif_journalier BIGINT NOT NULL
        CHECK (tarif_journalier > 0),

    forfait_km INT NOT NULL
        CHECK (forfait_km >= 0),

    prix_km_supplementaire BIGINT NOT NULL
        CHECK (prix_km_supplementaire >= 0),

    taux_taxe NUMERIC(5,2) NOT NULL DEFAULT 0
        CHECK (taux_taxe BETWEEN 0 AND 100),

    taux_remise NUMERIC(5,2) NOT NULL DEFAULT 0
        CHECK (taux_remise BETWEEN 0 AND 100),

    date_creation TIMESTAMPTZ NOT NULL
        DEFAULT CURRENT_TIMESTAMP,

    FOREIGN KEY (reservation_id, vehicule_id)
        REFERENCES dryft.reservations(id, vehicule_id)
        ON DELETE RESTRICT,

    CHECK (km_retour >= km_depart),

    CHECK (date_retour_reelle > date_depart),

    CONSTRAINT chk_location_statut
        CHECK (
            (
                statut IN ('PREPAREE', 'ANNULEE')
                AND date_depart IS NULL
                AND km_depart IS NULL
                AND date_retour_reelle IS NULL
                AND km_retour IS NULL
            )
            OR
            (
                statut = 'ACTIVE'
                AND date_depart IS NOT NULL
                AND km_depart IS NOT NULL
                AND date_retour_reelle IS NULL
                AND km_retour IS NULL
            )
            OR
            (
                statut = 'CLOTUREE'
                AND date_depart IS NOT NULL
                AND km_depart IS NOT NULL
                AND date_retour_reelle IS NOT NULL
                AND km_retour IS NOT NULL
            )
        )
);

-- Un véhicule ne peut avoir qu'une seule location active
CREATE UNIQUE INDEX idx_location_active_vehicule
ON dryft.locations(vehicule_id)
WHERE statut = 'ACTIVE';

-- Index de recherche
CREATE INDEX idx_reservations_client
ON dryft.reservations(client_id);

CREATE INDEX idx_reservations_vehicule
ON dryft.reservations(vehicule_id);

COMMIT;