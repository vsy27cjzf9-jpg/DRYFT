BEGIN;

-- Agences
CREATE TABLE dryft.agences (
    id INT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    nom VARCHAR(100) NOT NULL,
    ville VARCHAR(100) NOT NULL,
    adresse VARCHAR(255) NOT NULL,
    telephone VARCHAR(30),
    actif BOOLEAN NOT NULL DEFAULT TRUE
);

-- Catégories et tarifs
CREATE TABLE dryft.categories_vehicules (
    id INT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    code VARCHAR(50) NOT NULL UNIQUE,
    libelle VARCHAR(100) NOT NULL,
    tarif_journalier BIGINT NOT NULL CHECK (tarif_journalier > 0),
    forfait_km INT NOT NULL CHECK (forfait_km >= 0),
    prix_km_supplementaire BIGINT NOT NULL
        CHECK (prix_km_supplementaire >= 0)
);

-- Véhicules
CREATE TABLE dryft.vehicules (
    id BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    immatriculation VARCHAR(30) NOT NULL UNIQUE,
    marque VARCHAR(80) NOT NULL,
    modele VARCHAR(80) NOT NULL,
    annee SMALLINT NOT NULL CHECK (annee >= 1886),
    kilometrage INT NOT NULL DEFAULT 0 CHECK (kilometrage >= 0),

    statut VARCHAR(30) NOT NULL DEFAULT 'DISPONIBLE'
        CHECK (statut IN (
            'DISPONIBLE',
            'RESERVE',
            'EN_LOCATION',
            'MAINTENANCE',
            'HORS_SERVICE'
        )),

    agence_id INT NOT NULL,
    categorie_id INT NOT NULL,
    date_creation TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,

    FOREIGN KEY (agence_id)
        REFERENCES dryft.agences(id)
        ON DELETE RESTRICT,

    FOREIGN KEY (categorie_id)
        REFERENCES dryft.categories_vehicules(id)
        ON DELETE RESTRICT
);

-- Index
CREATE INDEX idx_vehicules_agence
ON dryft.vehicules(agence_id);

CREATE INDEX idx_vehicules_categorie
ON dryft.vehicules(categorie_id);

CREATE INDEX idx_vehicules_statut
ON dryft.vehicules(statut);

-- Catégories initiales et tarifs de démonstration
INSERT INTO dryft.categories_vehicules
    (code, libelle, tarif_journalier, forfait_km, prix_km_supplementaire)
VALUES
    ('ECONOMIQUE', 'Economique', 25000, 200, 150),
    ('SUV', 'SUV', 45000, 200, 250),
    ('PREMIUM', 'Premium', 80000, 200, 400);

-- Permissions de lecture
GRANT SELECT ON
    dryft.agences,
    dryft.categories_vehicules,
    dryft.vehicules
TO dryft_app;

COMMIT;