BEGIN;

CREATE TABLE dryft.clients (
    id BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,

    nom VARCHAR(100) NOT NULL,
    prenom VARCHAR(100) NOT NULL,

    cin VARCHAR(30) NOT NULL UNIQUE,
    numero_permis VARCHAR(50) NOT NULL UNIQUE,
    date_expiration_permis DATE NOT NULL,

    telephone VARCHAR(30) NOT NULL,
    email VARCHAR(254),
    adresse VARCHAR(255),

    utilisateur_id BIGINT UNIQUE,
    actif BOOLEAN NOT NULL DEFAULT TRUE,

    date_creation TIMESTAMPTZ NOT NULL
        DEFAULT CURRENT_TIMESTAMP,

    CONSTRAINT chk_client_cin
        CHECK (cin <> '' AND cin = UPPER(TRIM(cin))),

    CONSTRAINT chk_client_permis
        CHECK (TRIM(numero_permis) <> ''),

    FOREIGN KEY (utilisateur_id)
        REFERENCES dryft.utilisateurs(id)
        ON DELETE SET NULL
);

-- Index pour faciliter la recherche
CREATE INDEX idx_clients_nom_prenom
ON dryft.clients(nom, prenom);

COMMIT;