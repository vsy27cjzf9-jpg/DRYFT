BEGIN;

CREATE ROLE dryft_location_owner
NOLOGIN
NOSUPERUSER
NOCREATEDB
NOCREATEROLE
NOREPLICATION
NOBYPASSRLS;

GRANT USAGE ON SCHEMA dryft
TO dryft_location_owner;

GRANT SELECT, INSERT, UPDATE
ON dryft.reservations
TO dryft_location_owner;

GRANT SELECT (id, actif, date_expiration_permis)
ON dryft.clients
TO dryft_location_owner;

GRANT SELECT ON dryft.vehicules,
    dryft.categories_vehicules
TO dryft_location_owner;

GRANT UPDATE (statut, kilometrage)
ON dryft.vehicules
TO dryft_location_owner;

GRANT USAGE ON SEQUENCE dryft.reservations_id_seq
TO dryft_location_owner;

GRANT INSERT ON dryft.journal_audit
TO dryft_location_owner;

GRANT USAGE ON SEQUENCE dryft.journal_audit_id_seq
TO dryft_location_owner;

GRANT EXECUTE ON FUNCTION
    dryft.exiger_permission(TEXT, TEXT)
TO dryft_location_owner;


-- Create a confirmed reservation

CREATE FUNCTION dryft.creer_reservation(
    p_jeton TEXT,
    p_client_id BIGINT,
    p_vehicule_id BIGINT,
    p_date_debut TIMESTAMPTZ,
    p_date_fin TIMESTAMPTZ
)
RETURNS BIGINT
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = pg_catalog, pg_temp
AS $$
DECLARE
    v_utilisateur BIGINT;
    v_reservation BIGINT;
    v_statut TEXT;
BEGIN

    v_utilisateur := dryft.exiger_permission(
        p_jeton,
        'LOCATIONS_GESTION'
    );

    IF p_date_debut IS NULL
       OR p_date_fin IS NULL
       OR p_date_fin <= p_date_debut
       OR p_date_fin <= clock_timestamp() THEN

        RAISE EXCEPTION 'Periode de reservation invalide'
            USING ERRCODE = '23514';

    END IF;

    IF NOT EXISTS (
        SELECT 1
        FROM dryft.clients c
        WHERE c.id = p_client_id
          AND c.actif = TRUE
          AND c.date_expiration_permis >=
              (p_date_fin AT TIME ZONE 'Africa/Casablanca')::DATE
    ) THEN

        RAISE EXCEPTION 'Client inactif ou permis invalide';

    END IF;

    SELECT statut INTO v_statut
    FROM dryft.vehicules
    WHERE id = p_vehicule_id
    FOR NO KEY UPDATE;

    IF NOT FOUND
       OR v_statut IN ('MAINTENANCE', 'HORS_SERVICE') THEN

        RAISE EXCEPTION 'Vehicule indisponible';

    END IF;

    INSERT INTO dryft.reservations (
        client_id,
        vehicule_id,
        date_debut,
        date_fin,
        statut
    )
    VALUES (
        p_client_id,
        p_vehicule_id,
        p_date_debut,
        p_date_fin,
        'CONFIRMEE'
    )
    RETURNING id INTO v_reservation;

    INSERT INTO dryft.journal_audit (
        utilisateur_id,
        action,
        entite,
        entite_id
    )
    VALUES (
        v_utilisateur,
        'RESERVATION_CREATION',
        'reservations',
        v_reservation::TEXT
    );

    RETURN v_reservation;

END;
$$;


-- Read reservations

CREATE FUNCTION dryft.lister_reservations(
    p_jeton TEXT
)
RETURNS SETOF dryft.reservations
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = pg_catalog, pg_temp
AS $$
BEGIN

    PERFORM dryft.exiger_permission(
        p_jeton,
        'LOCATIONS_LECTURE'
    );

    RETURN QUERY

    SELECT r.*
    FROM dryft.reservations r
    ORDER BY r.date_debut DESC;

END;
$$;


-- Cancel a reservation

CREATE FUNCTION dryft.annuler_reservation(
    p_jeton TEXT,
    p_id BIGINT
)
RETURNS VOID
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = pg_catalog, pg_temp
AS $$
DECLARE
    v_utilisateur BIGINT;
BEGIN

    v_utilisateur := dryft.exiger_permission(
        p_jeton,
        'LOCATIONS_GESTION'
    );

    UPDATE dryft.reservations
    SET statut = 'ANNULEE'
    WHERE id = p_id

      AND statut IN (
          'CONFIRMEE',
          'EN_ATTENTE'
      );

    IF NOT FOUND THEN

        RAISE EXCEPTION 'Annulation impossible';

    END IF;

    INSERT INTO dryft.journal_audit (
        utilisateur_id,
        action,
        entite,
        entite_id
    )
    VALUES (
        v_utilisateur,
        'RESERVATION_ANNULATION',
        'reservations',
        p_id::TEXT
    );

END;
$$;


-- Security

REVOKE ALL ON FUNCTION
    dryft.creer_reservation(
        TEXT, BIGINT, BIGINT,
        TIMESTAMPTZ, TIMESTAMPTZ
    )
FROM PUBLIC;

REVOKE ALL ON FUNCTION
    dryft.lister_reservations(TEXT)
FROM PUBLIC;

REVOKE ALL ON FUNCTION
    dryft.annuler_reservation(TEXT, BIGINT)
FROM PUBLIC;


GRANT CREATE ON SCHEMA dryft
TO dryft_location_owner;

ALTER FUNCTION
    dryft.creer_reservation(
        TEXT, BIGINT, BIGINT,
        TIMESTAMPTZ, TIMESTAMPTZ
    )
OWNER TO dryft_location_owner;

ALTER FUNCTION
    dryft.lister_reservations(TEXT)
OWNER TO dryft_location_owner;

ALTER FUNCTION
    dryft.annuler_reservation(TEXT, BIGINT)
OWNER TO dryft_location_owner;

REVOKE CREATE ON SCHEMA dryft
FROM dryft_location_owner;


GRANT EXECUTE ON FUNCTION
    dryft.creer_reservation(
        TEXT, BIGINT, BIGINT,
        TIMESTAMPTZ, TIMESTAMPTZ
    )
TO dryft_app;

GRANT EXECUTE ON FUNCTION
    dryft.lister_reservations(TEXT)
TO dryft_app;

GRANT EXECUTE ON FUNCTION
    dryft.annuler_reservation(TEXT, BIGINT)
TO dryft_app;

REVOKE ALL ON dryft.reservations
FROM PUBLIC, dryft_app;

COMMIT;