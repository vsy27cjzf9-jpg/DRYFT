BEGIN;

-- Ajout de la date de naissance

ALTER TABLE dryft.clients
ADD COLUMN date_naissance DATE;

ALTER TABLE dryft.clients
ADD CONSTRAINT chk_client_date_naissance
CHECK (
    date_naissance IS NULL
    OR date_naissance <= CURRENT_DATE
);


-- Age minimum par categorie

ALTER TABLE dryft.categories_vehicules
ADD COLUMN age_minimum INTEGER;


-- Regles du cahier des charges final

UPDATE dryft.categories_vehicules
SET age_minimum = CASE code

    WHEN 'ECONOMIQUE' THEN 21
    WHEN 'SUV' THEN 23
    WHEN 'PREMIUM' THEN 25

END
WHERE code IN (
    'ECONOMIQUE',
    'SUV',
    'PREMIUM'
);


-- Contraintes d'integrite

ALTER TABLE dryft.categories_vehicules
ALTER COLUMN age_minimum SET NOT NULL;

ALTER TABLE dryft.categories_vehicules
ADD CONSTRAINT chk_categorie_age_minimum
CHECK (age_minimum >= 18);


COMMIT;


-- Verification des categories

SELECT
    code,
    age_minimum,
    tarif_journalier / 100.0 AS tarif_dh,
    forfait_km
FROM dryft.categories_vehicules
ORDER BY age_minimum;


-- Clients dont la date de naissance doit etre completee

SELECT COUNT(*) AS clients_sans_date_naissance
FROM dryft.clients
WHERE date_naissance IS NULL;