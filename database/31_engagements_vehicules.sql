BEGIN;

CREATE OR REPLACE FUNCTION dryft.flotte_vehicule_engage(
    p_id BIGINT
)
RETURNS BOOLEAN
LANGUAGE sql
STABLE
SET search_path TO pg_catalog, pg_temp
AS $$
    SELECT EXISTS (
        SELECT 1
        FROM dryft.reservations
        WHERE vehicule_id = p_id
          AND statut IN ('EN_ATTENTE', 'CONFIRMEE')
    )

    OR EXISTS (
        SELECT 1
        FROM dryft.locations
        WHERE vehicule_id = p_id
          AND statut IN ('PREPAREE', 'ACTIVE')
    )

    OR EXISTS (
        SELECT 1
        FROM dryft.maintenances
        WHERE vehicule_id = p_id
          AND statut IN ('PLANIFIEE', 'EN_COURS')
    );
$$;

COMMIT;