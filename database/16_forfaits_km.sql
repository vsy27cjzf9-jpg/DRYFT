BEGIN;

-- Mise à jour du forfait kilométrique
UPDATE dryft.categories_vehicules
SET forfait_km = 300
WHERE code IN ('ECONOMIQUE', 'SUV', 'PREMIUM')
  AND forfait_km = 200;

-- Vérification de la nouvelle règle métier
DO $$
BEGIN
    IF (
        SELECT COUNT(*)
        FROM dryft.categories_vehicules
        WHERE code IN ('ECONOMIQUE', 'SUV', 'PREMIUM')
          AND forfait_km = 300
    ) <> 3 THEN
        RAISE EXCEPTION 'Forfaits kilometriques incorrects';
    END IF;

    RAISE NOTICE 'SUCCESS: 3/3 forfaits mis a jour';
END;
$$;

COMMIT;

-- Affichage de la nouvelle tarification
SELECT
    code,
    tarif_journalier / 100.0 AS tarif_dh,
    forfait_km AS km_inclus,
    prix_km_supplementaire / 100.0 AS prix_km_dh
FROM dryft.categories_vehicules
ORDER BY tarif_journalier;