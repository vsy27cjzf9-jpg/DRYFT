BEGIN;

-- Rôles
CREATE TABLE dryft.roles (
    id INT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    code VARCHAR(50) NOT NULL UNIQUE,
    libelle VARCHAR(100) NOT NULL
);

-- Permissions
CREATE TABLE dryft.permissions (
    id INT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    code VARCHAR(100) NOT NULL UNIQUE,
    description TEXT
);

-- Association entre rôles et permissions
CREATE TABLE dryft.role_permissions (
    role_id INT NOT NULL,
    permission_id INT NOT NULL,

    PRIMARY KEY (role_id, permission_id),

    FOREIGN KEY (role_id)
        REFERENCES dryft.roles(id)
        ON DELETE CASCADE,

    FOREIGN KEY (permission_id)
        REFERENCES dryft.permissions(id)
        ON DELETE CASCADE
);

-- Utilisateurs
CREATE TABLE dryft.utilisateurs (
    id BIGINT GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    nom VARCHAR(100) NOT NULL,
    prenom VARCHAR(100) NOT NULL,
    email VARCHAR(254) NOT NULL,
    mot_de_passe_hash TEXT NOT NULL,
    role_id INT NOT NULL,
    actif BOOLEAN NOT NULL DEFAULT TRUE,
    date_creation TIMESTAMPTZ NOT NULL DEFAULT CURRENT_TIMESTAMP,

    CONSTRAINT chk_email
        CHECK (email = TRIM(email) AND email <> ''),

    FOREIGN KEY (role_id)
        REFERENCES dryft.roles(id)
        ON DELETE RESTRICT
);

-- Unicité des emails, indépendamment des majuscules
CREATE UNIQUE INDEX idx_utilisateurs_email
ON dryft.utilisateurs (LOWER(email));

-- Rôles initiaux
INSERT INTO dryft.roles (code, libelle)
VALUES
    ('ADMIN', 'Administrateur'),
    ('AGENT_LOCATION', 'Agent de location'),
    ('RESPONSABLE_FLOTTE', 'Responsable de flotte'),
    ('TECHNICIEN', 'Technicien'),
    ('CLIENT', 'Client');

-- Accès en lecture aux rôles et permissions
GRANT SELECT ON
    dryft.roles,
    dryft.permissions,
    dryft.role_permissions
TO dryft_app;

COMMIT;