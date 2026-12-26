BEGIN;

UPDATE dryft.categories_vehicules AS c
SET forfait_km = v.forfait_km,
    tarif_journalier = v.tarif_journalier
FROM (
    VALUES
        ('ECONOMIQUE', 300, 25000),
        ('SUV',        350, 45000),
        ('PREMIUM',    400, 85000)
) AS v(code, forfait_km, tarif_journalier)
WHERE c.code = v.code
  AND (
      c.forfait_km IS DISTINCT FROM v.forfait_km
      OR c.tarif_journalier IS DISTINCT FROM v.tarif_journalier
  );

DO $$
BEGIN
    IF (
        SELECT COUNT(*)
        FROM dryft.categories_vehicules
        WHERE
            (code = 'ECONOMIQUE'
             AND forfait_km = 300
             AND tarif_journalier = 25000
             AND prix_km_supplementaire = 150)

            OR

            (code = 'SUV'
             AND forfait_km = 350
             AND tarif_journalier = 45000
             AND prix_km_supplementaire = 250)

            OR

            (code = 'PREMIUM'
             AND forfait_km = 400
             AND tarif_journalier = 85000
             AND prix_km_supplementaire = 400)
    ) <> 3 THEN
        RAISE EXCEPTION 'Tarification finale incorrecte';
    END IF;

    RAISE NOTICE 'SUCCESS: Tarification finale validee';
END;
$$;

COMMIT;

SELECT
    code,
    tarif_journalier / 100.0 AS tarif_dh,
    forfait_km AS km_inclus,
    prix_km_supplementaire / 100.0 AS prix_km_dh
FROM dryft.categories_vehicules
ORDER BY tarif_journalier;