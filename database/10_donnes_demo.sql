BEGIN;

INSERT INTO dryft.agences (
    nom, ville, adresse, telephone
)
SELECT
    d.nom, d.ville, d.adresse, d.telephone
FROM (
    VALUES
        ('DRYFT Demo Casablanca', 'Casablanca',
         'Adresse fictive', '0600000000'),

        ('DRYFT Demo Rabat', 'Rabat',
         'Adresse fictive', '0600000000')
) AS d(nom, ville, adresse, telephone)
WHERE NOT EXISTS (
    SELECT 1
    FROM dryft.agences a
    WHERE a.nom = d.nom
);


INSERT INTO dryft.vehicules (
    immatriculation,
    marque,
    modele,
    annee,
    kilometrage,
    statut,
    agence_id,
    categorie_id
)
SELECT
    d.immatriculation,
    d.marque,
    d.modele,
    d.annee,
    d.kilometrage,
    d.statut,
    a.id,
    c.id

FROM (
    VALUES
        ('DEMO-001', 'Toyota', 'Yaris', 2025, 12500,
         'DISPONIBLE', 'DRYFT Demo Casablanca', 'ECONOMIQUE'),

        ('DEMO-002', 'Renault', 'Clio', 2024, 28000,
         'DISPONIBLE', 'DRYFT Demo Rabat', 'ECONOMIQUE'),

        ('DEMO-003', 'Hyundai', 'Tucson', 2025, 18000,
         'DISPONIBLE', 'DRYFT Demo Casablanca', 'SUV'),

        ('DEMO-004', 'Volkswagen', 'Tiguan', 2024, 32000,
         'DISPONIBLE', 'DRYFT Demo Rabat', 'SUV'),

        ('DEMO-005', 'BMW', 'Serie 3', 2025, 42580,
         'DISPONIBLE', 'DRYFT Demo Casablanca', 'PREMIUM'),

        ('DEMO-006', 'Mercedes-Benz', 'Classe C', 2025, 21000,
         'DISPONIBLE', 'DRYFT Demo Rabat', 'PREMIUM')

) AS d(
    immatriculation, marque, modele, annee,
    kilometrage, statut, agence, categorie
)

JOIN dryft.agences a ON a.nom = d.agence
JOIN dryft.categories_vehicules c ON c.code = d.categorie

ON CONFLICT (immatriculation) DO NOTHING;

COMMIT;