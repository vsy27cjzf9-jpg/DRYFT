BEGIN;

-- Permissions du proprietaire des operations
GRANT SELECT, INSERT, UPDATE
ON dryft.locations
TO dryft_location_owner;

GRANT USAGE
ON SEQUENCE dryft.locations_id_seq
TO dryft_location_owner;

GRANT SELECT (vehicule_id, statut)
ON dryft.maintenances
TO dryft_location_owner;

GRANT UPDATE (agence_id)
ON dryft.vehicules
TO dryft_location_owner;


-- ==========================================
-- 1. PREPARATION DU CONTRAT
-- ==========================================

CREATE FUNCTION dryft.preparer_location(
    p_jeton TEXT,
    p_reservation_id BIGINT
)
RETURNS BIGINT
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = pg_catalog, pg_temp
AS $$
DECLARE
    v_utilisateur BIGINT;
    v_location_id BIGINT;
    r dryft.reservations%ROWTYPE;
BEGIN
    v_utilisateur := dryft.exiger_permission(
        p_jeton, 'LOCATIONS_GESTION'
    );

    SELECT *
    INTO r
    FROM dryft.reservations
    WHERE id = p_reservation_id
    FOR UPDATE;

    IF NOT FOUND OR r.statut <> 'CONFIRMEE' THEN
        RAISE EXCEPTION
            'Reservation non valide';
    END IF;

    IF r.date_fin <= clock_timestamp() THEN
        RAISE EXCEPTION
            'Reservation expiree';
    END IF;

    INSERT INTO dryft.locations (
        numero_contrat,
        reservation_id,
        vehicule_id,
        tarif_journalier,
        forfait_km,
        prix_km_supplementaire,
        statut
    )
    VALUES (
        'CTR-' || r.id,
        r.id,
        r.vehicule_id,
        r.tarif_journalier,
        r.forfait_km,
        r.prix_km_supplementaire,
        'PREPAREE'
    )
    RETURNING id INTO v_location_id;

    UPDATE dryft.reservations
    SET statut = 'CONVERTIE'
    WHERE id = r.id;

    INSERT INTO dryft.journal_audit (
        utilisateur_id, action,
        entite, entite_id, details
    )
    VALUES (
        v_utilisateur,
        'LOCATION_PREPARATION',
        'locations',
        v_location_id::TEXT,
        jsonb_build_object(
            'reservation_id', r.id
        )
    );

    RETURN v_location_id;
END;
$$;


-- ==========================================
-- 2. DEPART DU VEHICULE
-- ==========================================

CREATE FUNCTION dryft.demarrer_location(
    p_jeton TEXT,
    p_location_id BIGINT,
    p_km_depart INTEGER,
    p_carburant NUMERIC,
    p_etat TEXT,
    p_observations TEXT DEFAULT NULL
)
RETURNS VOID
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = pg_catalog, pg_temp
AS $$
DECLARE
    v_utilisateur BIGINT;
    v_date TIMESTAMPTZ;
    l dryft.locations%ROWTYPE;
    r dryft.reservations%ROWTYPE;
    v dryft.vehicules%ROWTYPE;
BEGIN
    v_utilisateur := dryft.exiger_permission(
        p_jeton, 'LOCATIONS_GESTION'
    );

    SELECT *
    INTO l
    FROM dryft.locations
    WHERE id = p_location_id
    FOR UPDATE;

    IF NOT FOUND OR l.statut <> 'PREPAREE' THEN
        RAISE EXCEPTION
            'Location non preparee';
    END IF;

    SELECT *
    INTO r
    FROM dryft.reservations
    WHERE id = l.reservation_id
    FOR UPDATE;

    IF NOT FOUND OR r.statut <> 'CONVERTIE' THEN
        RAISE EXCEPTION
            'Reservation invalide';
    END IF;

    SELECT *
    INTO v
    FROM dryft.vehicules
    WHERE id = l.vehicule_id
    FOR NO KEY UPDATE;

    IF NOT FOUND
       OR v.statut NOT IN ('DISPONIBLE', 'RESERVE')
    THEN
        RAISE EXCEPTION
            'Vehicule indisponible';
    END IF;

    IF v.agence_id <> r.agence_depart_id THEN
        RAISE EXCEPTION
            'Agence de depart incorrecte';
    END IF;

    v_date := clock_timestamp();

    IF v_date < r.date_debut
       OR v_date >= r.date_fin
    THEN
        RAISE EXCEPTION
            'Depart hors periode de reservation';
    END IF;

    IF NOT EXISTS (
        SELECT 1
        FROM dryft.clients
        WHERE id = r.client_id
          AND actif = TRUE
          AND date_expiration_permis >=
              (r.date_fin AT TIME ZONE
                  'Africa/Casablanca')::DATE
    ) THEN
        RAISE EXCEPTION
            'Client ou permis invalide';
    END IF;

    IF p_km_depart IS NULL
       OR p_km_depart < v.kilometrage
    THEN
        RAISE EXCEPTION
            'Kilometrage de depart invalide';
    END IF;

    IF p_carburant IS NULL
       OR p_carburant NOT BETWEEN 0 AND 100
    THEN
        RAISE EXCEPTION
            'Niveau de carburant invalide';
    END IF;

    IF p_etat IS NULL OR p_etat NOT IN (
        'BON_ETAT',
        'DOMMAGES_MINEURS'
    ) THEN
        RAISE EXCEPTION
            'Etat du vehicule incompatible avec le depart';
    END IF;

    IF p_etat = 'DOMMAGES_MINEURS'
       AND NULLIF(btrim(p_observations), '') IS NULL
    THEN
        RAISE EXCEPTION
            'Observations obligatoires';
    END IF;

    UPDATE dryft.locations
    SET
        statut = 'ACTIVE',
        date_depart = v_date,
        km_depart = p_km_depart,
        carburant_depart = p_carburant,
        etat_depart = p_etat,
        observations_depart = p_observations
    WHERE id = l.id;

    UPDATE dryft.vehicules
    SET
        statut = 'EN_LOCATION',
        kilometrage = p_km_depart
    WHERE id = v.id;

    INSERT INTO dryft.journal_audit (
        utilisateur_id, action,
        entite, entite_id, details
    )
    VALUES (
        v_utilisateur,
        'LOCATION_DEPART',
        'locations',
        l.id::TEXT,
        jsonb_build_object(
            'kilometrage', p_km_depart,
            'carburant', p_carburant,
            'etat', p_etat
        )
    );
END;
$$;


-- ==========================================
-- 3. RETOUR DU VEHICULE
-- ==========================================

CREATE FUNCTION dryft.cloturer_location(
    p_jeton TEXT,
    p_location_id BIGINT,
    p_km_retour INTEGER,
    p_carburant NUMERIC,
    p_etat TEXT,
    p_observations TEXT DEFAULT NULL
)
RETURNS VOID
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = pg_catalog, pg_temp
AS $$
DECLARE
    v_utilisateur BIGINT;
    v_date TIMESTAMPTZ;
    l dryft.locations%ROWTYPE;
    r dryft.reservations%ROWTYPE;
    v dryft.vehicules%ROWTYPE;
BEGIN
    v_utilisateur := dryft.exiger_permission(
        p_jeton, 'LOCATIONS_GESTION'
    );

    SELECT *
    INTO l
    FROM dryft.locations
    WHERE id = p_location_id
    FOR UPDATE;

    IF NOT FOUND OR l.statut <> 'ACTIVE' THEN
        RAISE EXCEPTION
            'Location non active';
    END IF;

    SELECT *
    INTO r
    FROM dryft.reservations
    WHERE id = l.reservation_id;

    SELECT *
    INTO v
    FROM dryft.vehicules
    WHERE id = l.vehicule_id
    FOR NO KEY UPDATE;

    IF NOT FOUND OR v.statut <> 'EN_LOCATION' THEN
        RAISE EXCEPTION
            'Statut vehicule incoherent';
    END IF;

    IF p_km_retour IS NULL
       OR p_km_retour < l.km_depart
       OR p_km_retour < v.kilometrage
    THEN
        RAISE EXCEPTION
            'Kilometrage de retour invalide';
    END IF;

    IF p_carburant IS NULL
       OR p_carburant NOT BETWEEN 0 AND 100
    THEN
        RAISE EXCEPTION
            'Niveau de carburant invalide';
    END IF;

    IF p_etat IS NULL OR p_etat NOT IN (
        'BON_ETAT',
        'DOMMAGES_MINEURS',
        'DOMMAGES_MAJEURS'
    ) THEN
        RAISE EXCEPTION
            'Etat du vehicule invalide';
    END IF;

    IF p_etat <> 'BON_ETAT'
       AND NULLIF(btrim(p_observations), '') IS NULL
    THEN
        RAISE EXCEPTION
            'Observations obligatoires';
    END IF;

    v_date := clock_timestamp();

    IF v_date <= l.date_depart THEN
        RAISE EXCEPTION
            'Date de retour incorrecte';
    END IF;

    UPDATE dryft.locations
    SET
        statut = 'CLOTUREE',
        date_retour_reelle = v_date,
        km_retour = p_km_retour,
        carburant_retour = p_carburant,
        etat_retour = p_etat,
        observations_retour = p_observations
    WHERE id = l.id;

    UPDATE dryft.vehicules
    SET
        kilometrage = p_km_retour,
        agence_id = r.agence_retour_id,
        statut = CASE
            WHEN p_etat = 'DOMMAGES_MAJEURS'
                THEN 'HORS_SERVICE'
            ELSE 'DISPONIBLE'
        END
    WHERE id = v.id;

    INSERT INTO dryft.journal_audit (
        utilisateur_id, action,
        entite, entite_id, details
    )
    VALUES (
        v_utilisateur,
        'LOCATION_RETOUR',
        'locations',
        l.id::TEXT,
        jsonb_build_object(
            'kilometrage', p_km_retour,
            'distance', p_km_retour - l.km_depart,
            'carburant', p_carburant,
            'etat', p_etat,
            'agence_retour', r.agence_retour_id
        )
    );
END;
$$;


-- ==========================================
-- 4. CONSULTATION DES LOCATIONS
-- ==========================================

CREATE FUNCTION dryft.lister_locations(
    p_jeton TEXT
)
RETURNS SETOF dryft.locations
LANGUAGE plpgsql
SECURITY DEFINER
SET search_path = pg_catalog, pg_temp
AS $$
BEGIN
    PERFORM dryft.exiger_permission(
        p_jeton, 'LOCATIONS_LECTURE'
    );

    RETURN QUERY
    SELECT *
    FROM dryft.locations
    ORDER BY id DESC;
END;
$$;


-- ==========================================
-- 5. SECURISATION DES FONCTIONS
-- ==========================================

REVOKE ALL ON FUNCTION
    dryft.preparer_location(TEXT, BIGINT)
FROM PUBLIC;

REVOKE ALL ON FUNCTION
    dryft.demarrer_location(
        TEXT, BIGINT, INTEGER, NUMERIC, TEXT, TEXT
    )
FROM PUBLIC;

REVOKE ALL ON FUNCTION
    dryft.cloturer_location(
        TEXT, BIGINT, INTEGER, NUMERIC, TEXT, TEXT
    )
FROM PUBLIC;

REVOKE ALL ON FUNCTION
    dryft.lister_locations(TEXT)
FROM PUBLIC;


GRANT CREATE ON SCHEMA dryft
TO dryft_location_owner;


ALTER FUNCTION
    dryft.preparer_location(TEXT, BIGINT)
OWNER TO dryft_location_owner;

ALTER FUNCTION
    dryft.demarrer_location(
        TEXT, BIGINT, INTEGER, NUMERIC, TEXT, TEXT
    )
OWNER TO dryft_location_owner;

ALTER FUNCTION
    dryft.cloturer_location(
        TEXT, BIGINT, INTEGER, NUMERIC, TEXT, TEXT
    )
OWNER TO dryft_location_owner;

ALTER FUNCTION
    dryft.lister_locations(TEXT)
OWNER TO dryft_location_owner;


REVOKE CREATE ON SCHEMA dryft
FROM dryft_location_owner;


GRANT EXECUTE ON FUNCTION
    dryft.preparer_location(TEXT, BIGINT)
TO dryft_app;

GRANT EXECUTE ON FUNCTION
    dryft.demarrer_location(
        TEXT, BIGINT, INTEGER, NUMERIC, TEXT, TEXT
    )
TO dryft_app;

GRANT EXECUTE ON FUNCTION
    dryft.cloturer_location(
        TEXT, BIGINT, INTEGER, NUMERIC, TEXT, TEXT
    )
TO dryft_app;

GRANT EXECUTE ON FUNCTION
    dryft.lister_locations(TEXT)
TO dryft_app;

REVOKE ALL ON dryft.locations
FROM PUBLIC, dryft_app;

COMMIT;