BEGIN;

ALTER TABLE dryft.reservations

ADD COLUMN agence_depart_id INTEGER
    REFERENCES dryft.agences(id),

ADD COLUMN agence_retour_id INTEGER
    REFERENCES dryft.agences(id),

ADD COLUMN tarif_journalier BIGINT
    CHECK (tarif_journalier > 0),

ADD COLUMN forfait_km INTEGER
    CHECK (forfait_km >= 0),

ADD COLUMN prix_km_supplementaire BIGINT
    CHECK (prix_km_supplementaire >= 0);


-- Initialisation des reservations existantes
UPDATE dryft.reservations r
SET
    agence_depart_id = v.agence_id,
    agence_retour_id = v.agence_id,
    tarif_journalier = COALESCE(
        l.tarif_journalier, c.tarif_journalier
    ),
    forfait_km = COALESCE(
        l.forfait_km, c.forfait_km
    ),
    prix_km_supplementaire = COALESCE(
        l.prix_km_supplementaire,
        c.prix_km_supplementaire
    )
FROM dryft.vehicules v
JOIN dryft.categories_vehicules c
    ON c.id = v.categorie_id
LEFT JOIN dryft.locations l
    ON l.vehicule_id = v.id
    AND l.reservation_id IS NOT NULL
WHERE r.vehicule_id = v.id
  AND (
      l.reservation_id = r.id
      OR NOT EXISTS (
          SELECT 1
          FROM dryft.locations x
          WHERE x.reservation_id = r.id
      )
  );


-- Initialisation automatique des nouvelles reservations
CREATE FUNCTION dryft.initialiser_reservation()
RETURNS TRIGGER
LANGUAGE plpgsql
AS $$
DECLARE
    v_agence INTEGER;
    v_tarif BIGINT;
    v_forfait INTEGER;
    v_prix_km BIGINT;
BEGIN
    SELECT
        v.agence_id,
        c.tarif_journalier,
        c.forfait_km,
        c.prix_km_supplementaire
    INTO
        v_agence,
        v_tarif,
        v_forfait,
        v_prix_km
    FROM dryft.vehicules v
    JOIN dryft.categories_vehicules c
        ON c.id = v.categorie_id
    WHERE v.id = NEW.vehicule_id
    FOR NO KEY UPDATE OF v;

    IF NOT FOUND THEN
        RAISE EXCEPTION 'Vehicule introuvable';
    END IF;

    NEW.agence_depart_id :=
        COALESCE(NEW.agence_depart_id, v_agence);

    NEW.agence_retour_id :=
        COALESCE(NEW.agence_retour_id,
                 NEW.agence_depart_id);

    IF NEW.agence_depart_id <> v_agence THEN
        RAISE EXCEPTION
            'Agence de depart incorrecte';
    END IF;

    NEW.tarif_journalier := v_tarif;
    NEW.forfait_km := v_forfait;
    NEW.prix_km_supplementaire := v_prix_km;

    RETURN NEW;
END;
$$;


CREATE TRIGGER trg_initialiser_reservation
BEFORE INSERT ON dryft.reservations
FOR EACH ROW
EXECUTE FUNCTION dryft.initialiser_reservation();


ALTER TABLE dryft.reservations
    ALTER COLUMN agence_depart_id SET NOT NULL,
    ALTER COLUMN agence_retour_id SET NOT NULL,
    ALTER COLUMN tarif_journalier SET NOT NULL,
    ALTER COLUMN forfait_km SET NOT NULL,
    ALTER COLUMN prix_km_supplementaire SET NOT NULL;

REVOKE ALL ON FUNCTION dryft.initialiser_reservation()
FROM PUBLIC;

COMMIT;