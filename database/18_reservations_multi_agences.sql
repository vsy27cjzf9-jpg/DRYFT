BEGIN;

GRANT SELECT (id, actif)
ON dryft.agences
TO dryft_location_owner;


CREATE FUNCTION dryft.creer_reservation(
    p_jeton TEXT,
    p_client_id BIGINT,
    p_vehicule_id BIGINT,
    p_date_debut TIMESTAMPTZ,
    p_date_fin TIMESTAMPTZ,
    p_agence_depart_id INTEGER,
    p_agence_retour_id INTEGER
)
RETURNS BIGINT
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = pg_catalog, pg_temp
AS $$
DECLARE
    v_utilisateur_id BIGINT;
    v_reservation_id BIGINT;
BEGIN

    -- Verification des permissions
    v_utilisateur_id := dryft.exiger_permission(
        p_jeton,
        'LOCATIONS_GESTION'
    );

    -- Verification de l'agence de depart
    IF NOT EXISTS (
        SELECT 1
        FROM dryft.agences
        WHERE id = p_agence_depart_id
          AND actif = TRUE
    ) THEN
        RAISE EXCEPTION 'Agence de depart invalide';
    END IF;

    -- Verification de l'agence de retour
    IF NOT EXISTS (
        SELECT 1
        FROM dryft.agences
        WHERE id = p_agence_retour_id
          AND actif = TRUE
    ) THEN
        RAISE EXCEPTION 'Agence de retour invalide';
    END IF;

    -- Reutilisation de la fonction securisee existante
    v_reservation_id := dryft.creer_reservation(
        p_jeton,
        p_client_id,
        p_vehicule_id,
        p_date_debut,
        p_date_fin
    );

    -- Enregistrement de l'agence de retour
    UPDATE dryft.reservations
    SET agence_retour_id = p_agence_retour_id
    WHERE id = v_reservation_id
      AND agence_depart_id = p_agence_depart_id;

    IF NOT FOUND THEN
        RAISE EXCEPTION
            'Le vehicule ne se trouve pas dans cette agence';
    END IF;

    -- Journalisation
    INSERT INTO dryft.journal_audit (
        utilisateur_id,
        action,
        entite,
        entite_id,
        details
    )
    VALUES (
        v_utilisateur_id,
        'RESERVATION_AGENCES',
        'reservations',
        v_reservation_id::TEXT,
        jsonb_build_object(
            'agence_depart', p_agence_depart_id,
            'agence_retour', p_agence_retour_id
        )
    );

    RETURN v_reservation_id;

END;
$$;


REVOKE ALL ON FUNCTION dryft.creer_reservation(
    TEXT, BIGINT, BIGINT,
    TIMESTAMPTZ, TIMESTAMPTZ,
    INTEGER, INTEGER
)
FROM PUBLIC;


GRANT CREATE ON SCHEMA dryft
TO dryft_location_owner;


ALTER FUNCTION dryft.creer_reservation(
    TEXT, BIGINT, BIGINT,
    TIMESTAMPTZ, TIMESTAMPTZ,
    INTEGER, INTEGER
)
OWNER TO dryft_location_owner;


REVOKE CREATE ON SCHEMA dryft
FROM dryft_location_owner;


GRANT EXECUTE ON FUNCTION dryft.creer_reservation(
    TEXT, BIGINT, BIGINT,
    TIMESTAMPTZ, TIMESTAMPTZ,
    INTEGER, INTEGER
)
TO dryft_app;

COMMIT;